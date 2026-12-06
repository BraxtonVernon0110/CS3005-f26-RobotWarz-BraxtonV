#include "Arena.h"
#include "cmath"
#include <set>
#include <algorithm>
#include <filesystem>
#include <dlfcn.h>
#include <cstdlib>
#include <string>
#include <iomanip>
#include <stdexcept>
#include <thread>
#include <chrono>

Arena::Arena(int rows, int cols){
    m_rows = rows;
    m_cols = cols;
    m_board.resize(m_rows);
    for (int row = 0; row < m_rows; row++){
        m_board[row].resize(m_cols, '.');
    }
}

int Arena::getRows() const{
    return m_rows;
}

int Arena::getCols() const{
    return m_cols;
}

void Arena::displayBoard() const{
    for (int row = 0; row < m_rows; row++){
        for (int col = 0; col < m_cols; col++){

            char cell = m_board[row][col];

            if (cell == 'R' || cell == 'X'){
                char symbol = '?';

                for (RobotBase* robot : m_robots){
                    int robot_row;
                    int robot_col;

                    robot->get_current_location(
                        robot_row, robot_col
                    );

                    if (robot_row == row && robot_col == col){
                        symbol = robot->m_character;
                        break;
                    }
                }

                std::cout << cell << symbol << " ";
            }
            else{
                std::cout << std::setw(2) << cell << " ";
            }
        }

        std::cout << "\n";
    }
}

bool Arena::isInBounds(int rows, int col) const{
    if (rows >= m_rows || col >= m_cols || rows < 0 || col <0){
        return false;
    }
    if (m_board[rows][col] == ' '){
        return false;
    }
    return true;
}

bool Arena::placeObsticle(int row, int col, char obsicle){
    if (!isInBounds(row, col)){
        return false;
    }

    if (m_board[row][col] != '.'){
        return false;
    }

    if (obsicle != 'M' && obsicle != 'P' && obsicle != 'F'){
        return false;
    }
    m_board[row][col] = obsicle;
    return true;
}


void Arena::Circle(){
    int center_row = m_rows /2;
    int center_col = m_cols/2;
    
    int outer_radius = std::min(m_rows, m_cols) / 2-1;
    int inner_raidus = 2;
    for (int row = 0; row < m_rows; row++){
        for(int col = 0; col < m_cols; col++){
            int dx = col - center_col;
            int dy = row - center_row;
            double distance = std::sqrt(dx * dx + dy * dy);
            if (std::abs(distance - outer_radius) < 0.5){
                m_board[row][col] = 'M';
            }
            if (distance <= inner_raidus){
                m_board[row][col] = 'M';
            }
            
            if (distance > outer_radius +0.5){
                m_board[row][col] = ' ';
            }
        }
    }
}

void Arena::randomPlaceMent(int amount, char obsticle){
    int count = 0;
    for (int rows = 0; rows < m_rows; rows++){
        for (int cols = 0; cols < m_cols; cols++){
            if (m_board[rows][cols] == '.'){
                count++;
            }
        }
    }

    if (amount > count){
        std::cout << "Too many" << std::endl; 
        return;
    }

    if (obsticle != 'M' && obsticle != 'P' && obsticle != 'F'){
        return;
    }

    while (amount > 0){
        int row = rand() % m_rows;
        int col = rand() % m_cols;
        if (placeObsticle(row, col, obsticle)){
            amount = amount -1;
        }
    }
}


void Arena::loadRobot(){

    if (!std::filesystem::is_directory("./robots")){
        std::cerr << "Robots folder not found." << std::endl;
        return;
    }   
    for (const auto& entry : std::filesystem::directory_iterator("./robots")){

        std::string filename = entry.path().filename().string();

        if (!entry.is_regular_file() ||
            entry.path().extension() != ".cpp" ||
            !filename.starts_with("Robot_")){
            continue;
        }

        std::string source = entry.path().string();

        std::string shared_lib = "./robots/lib" +
            entry.path().stem().string() + ".so";

        // Compile the robot
        std::string compile_cmd = "g++ -shared -fPIC -o \"" +
            shared_lib + "\" \"" + source +
            "\" RobotBase.o -I. -std=c++20";

        std::cout << "Compiling: " << filename << std::endl;

        if (std::system(compile_cmd.c_str()) != 0){
            std::cerr << "Compilation failed." << std::endl;
            continue;
        }

        // Load the shared library
        void* handle = dlopen(shared_lib.c_str(), RTLD_LAZY);

        if (!handle){
            std::cerr << dlerror() << std::endl;
            continue;
        }

        // Find the robot creation function
        RobotFactory create_robot =
            (RobotFactory)dlsym(handle, "create_robot");

        if (!create_robot){
            std::cerr << "Could not create robot." << std::endl;
            dlclose(handle);
            continue;
        }

        // Create the robot object
        RobotBase* robot = create_robot();

        if (!robot){
            dlclose(handle);
            continue;
        }

        if (robot->m_name == "Blank_Robot"){
            robot->m_name = entry.path().stem().string().substr(6);
        }

        // Store the robot and library
        m_robots.push_back(robot);
        m_handlers.push_back(handle);

        std::cout << "Loaded: " << robot->m_name << std::endl;
    }
}

void Arena::runRound(){
    for (RobotBase* robot : m_robots){

        if (livingRobots() <= 1){
            break;
        }

        if (robot->get_health() <= 0){
            continue;
        }

        if (m_live){
            displayBoard();

            std::cout << "\n"
                      << robot->print_stats()
                      << "\n";
        }

        robotTurn(robot);

        if (m_live){
            std::this_thread::sleep_for(
                std::chrono::duration<double>(
                    m_sleepInterval
                )
            );
        }
    }
}

void Arena::spawnRobots(){
    std::size_t available = 0;

    for (int row = 0; row < m_rows; row++){
        for (int col = 0; col < m_cols; col++){
            if (m_board[row][col] == '.'){
                available++;
            }
        }
    }

    if (m_robots.size() > available){
        throw std::runtime_error("Not enough room for robots!");
    }

    // Save the original terrain before spawning
    m_terrain = m_board;

    std::string symbols =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";

    if (m_robots.size() > symbols.size()){
        throw std::runtime_error("Too many robots!");
    }

    std::size_t index = 0;

    for (RobotBase* robot : m_robots){
        int row = rand() % m_rows;
        int col = rand() % m_cols;

        while (m_board[row][col] != '.'){
            row = rand() % m_rows;
            col = rand() % m_cols;
        }

        robot->set_boundaries(m_rows, m_cols);
        robot->move_to(row, col);

        robot->m_character = symbols[index++];

        while (robot->get_grenades() > 10){
            robot->decrement_grenades();
        }

        m_board[row][col] = 'R';
    }
}

void Arena::moveRobot(RobotBase* robot, int direction, int distance){
    if (robot->get_health() <= 0){
        return;
    }

    if (direction < 1 || direction > 8){
        return;
    }

    int row;
    int col;

    robot->get_current_location(row, col);

    distance = std::min(distance, robot->get_move_speed());

    for (int step = 0; step < distance; step++){

        int next_row = row + directions[direction].first;
        int next_col = col + directions[direction].second;

        if (!isInBounds(next_row, next_col)){
            return;
        }

        char cell = m_board[next_row][next_col];

        // Blocked by a mound or another robot
        if (cell == 'M' || cell == 'R' || cell == 'X'){
            return;
        }

        // Restore the terrain underneath the robot
        m_board[row][col] = m_terrain[row][col];

        // Move the robot
        robot->move_to(next_row, next_col);
        m_board[next_row][next_col] = 'R';

        row = next_row;
        col = next_col;

        // Robot falls into a pit
        if (cell == 'P'){
            robot->disable_movement();

            std::cout << robot->m_name
                      << " fell into a pit!\n";

            return;
        }

        // Robot walks through a flamethrower
        if (cell == 'F'){
            int damage = 30 + rand() % 21;

            damageRobot(robot, damage);

            if (robot->get_health() <= 0){
                return;
            }
        }
    }
}

void Arena::robotTurn(RobotBase* robot){
    if (robot->get_health() <= 0){
        return;
    }

    int radar_direction = 0;

    robot->get_radar_direction(radar_direction);

    std::vector<RadarObj> results =
        scanRadar(robot, radar_direction);

    if (m_live){
        std::cout << "Radar direction: "
                  << radar_direction << "\n";

        std::cout << "Radar detected: ";

        if (results.empty()){
            std::cout << "Nothing";
        }

        for (const RadarObj& obj : results){
            std::cout << obj.m_type
                      << " at (" << obj.m_row
                      << ", " << obj.m_col << ") ";
        }

        std::cout << "\n";
    }

    robot->process_radar_results(results);

    int shot_row = 0;
    int shot_col = 0;

    if (robot->get_shot_location(shot_row, shot_col)){

        if (m_live){
            std::cout << robot->m_name
                      << " firing at ("
                      << shot_row << ", "
                      << shot_col << ")\n";
        }

        shootRobot(robot, shot_row, shot_col);
    }
    else{
        int direction = 0;
        int distance = 0;

        robot->get_move_direction(direction, distance);

        int old_row, old_col;
        robot->get_current_location(old_row, old_col);

        moveRobot(robot, direction, distance);

        int new_row, new_col;
        robot->get_current_location(new_row, new_col);

        if (m_live){
            std::cout << robot->m_name
                      << " moved from ("
                      << old_row << ", " << old_col
                      << ") to ("
                      << new_row << ", " << new_col
                      << ")\n";
        }
    }
}


std::vector<RadarObj> Arena::scanRadar(RobotBase* robot, int direction){
    std::vector<RadarObj> results;

    int row;
    int col;

    robot->get_current_location(row, col);

    if (direction < 0 || direction > 8){
        return results;
    }

    // Scan the eight surrounding cells
    if (direction == 0){
        for (int i = 1; i <= 8; i++){
            int next_row = row + directions[i].first;
            int next_col = col + directions[i].second;

            if (isInBounds(next_row, next_col)){
                if (m_board[next_row][next_col] != '.'){
                    results.push_back(
                        RadarObj(m_board[next_row][next_col],
                                 next_row, next_col)
                    );
                }
            }
        }

        return results;
    }

    // Scan toward the edge of the arena
    int dr = directions[direction].first;
    int dc = directions[direction].second;

    int max_distance = std::max(m_rows, m_cols);

    for (int step = 1; step <= max_distance; step++){

        int scan_row = row + dr * step;
        int scan_col = col + dc * step;

        // Make the radar three cells wide
        for (int side = -1; side <= 1; side++){

            int next_row = scan_row;
            int next_col = scan_col;

            if (dr == 0){
                next_row += side;
            }
            else{
                next_col += side;
            }

            if (!isInBounds(next_row, next_col)){
                continue;
            }

            if (m_board[next_row][next_col] != '.'){
                results.push_back(
                    RadarObj(m_board[next_row][next_col],
                             next_row, next_col)
                );
            }
        }
    }

    return results;
}

void Arena::damageRobot(RobotBase* robot, int damage){
    if (robot->get_health() <= 0){
        return;
    }

    double reduction = robot->get_armor() * 0.1;

    int final_damage = damage * (1.0 - reduction);

    robot->take_damage(final_damage);
    robot->reduce_armor(1);

    std::cout << robot->m_name << " takes " << final_damage << " damage. Health: " << robot->get_health() << std::endl;

    if (robot->get_health() <= 0){
        int row;
        int col;

        robot->get_current_location(row, col);

        m_board[row][col] = 'X';

        std::cout << robot->m_name << " has been eliminated!" << std::endl;
    }
}

void Arena::shootRobot(RobotBase* robot, int shot_row, int shot_col){
    int row;
    int col;

    robot->get_current_location(row, col);

    if (!isInBounds(shot_row, shot_col)){
        return;
    }

    int dr = shot_row - row;
    int dc = shot_col - col;

    if (dr == 0 && dc == 0){
        return;
    }

    std::set<std::pair<int, int>> affected;

    int min_damage = 0;
    int max_damage = 0;

    switch (robot->get_weapon()){

        case hammer:
            min_damage = 50;
            max_damage = 60;

            if (std::abs(dr) <= 1 && std::abs(dc) <= 1){
                affected.insert({shot_row, shot_col});
            }
            break;

        case grenade:
            if (robot->get_grenades() <= 0){
                return;
            }

            robot->decrement_grenades();

            min_damage = 10;
            max_damage = 40;

            for (int r = -1; r <= 1; r++){
                for (int c = -1; c <= 1; c++){
                    affected.insert({
                        shot_row + r,
                        shot_col + c
                    });
                }
            }
            break;

        case railgun:
        case flamethrower: {
            bool isRailgun = robot->get_weapon() == railgun;

            min_damage = isRailgun ? 10 : 30;
            max_damage = isRailgun ? 20 : 50;

            int length = std::max(std::abs(dr), std::abs(dc));

            double row_step = static_cast<double>(dr) / length;
            double col_step = static_cast<double>(dc) / length;

            int range = isRailgun
                ? std::max(m_rows, m_cols)
                : 4;

            for (int step = 1; step <= range; step++){
                int r = std::lround(row + row_step * step);
                int c = std::lround(col + col_step * step);

                if (isRailgun){
                    affected.insert({r, c});
                }
                else{
                    for (int side = -1; side <= 1; side++){
                        if (std::abs(dr) >= std::abs(dc)){
                            affected.insert({r, c + side});
                        }
                        else{
                            affected.insert({r + side, c});
                        }
                    }
                }
            }

            break;
        }
    }

    // Check whether any robots are inside the affected cells
    for (RobotBase* target : m_robots){

        if (target == robot || target->get_health() <= 0){
            continue;
        }

        int target_row;
        int target_col;

        target->get_current_location(target_row, target_col);

        if (affected.contains({target_row, target_col})){

            int damage = min_damage +
                rand() % (max_damage - min_damage + 1);

            damageRobot(target, damage);
        }
    }
}

int Arena::livingRobots() const{
    int count = 0;

    for (RobotBase* robot : m_robots){
        if (robot->get_health() > 0){
            count++;
        }
    }

    return count;
}

void Arena::announceWinner() const{
    std::cout << "\n==========================\n";

    if (livingRobots() == 1){
        for (RobotBase* robot : m_robots){
            if (robot->get_health() > 0){
                std::cout << "WINNER: "
                          << robot->m_name << "\n";

                std::cout << robot->print_stats() << "\n";
            }
        }
    }
    else{
        std::cout << "Game ended in a draw!\n";
    }

    std::cout << "==========================\n";
}


void Arena::setGameSettings(bool live, double sleepInterval){
    m_live = live;
    m_sleepInterval = sleepInterval;
}

Arena::~Arena(){
    for (RobotBase* robot : m_robots){
        delete robot;
    }

    m_robots.clear();

    for (void* handle : m_handlers){
        dlclose(handle);
    }

    m_handlers.clear();
}


