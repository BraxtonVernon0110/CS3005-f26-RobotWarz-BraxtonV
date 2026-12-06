#include "Arena.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <cmath>

int main(int argc, char* argv[]){
    srand(time(nullptr));

    if (argc < 2){
        std::cerr << "Usage: ./RobotWarz config.txt\n";
        return 1;
    }

    std::ifstream config(argv[1]);

    if (!config){
        std::cerr << "Unable to open configuration file.\n";
        return 1;
    }

    int rows = 31;
    int cols = 31;
    int maxRounds = 10000;

    double sleepInterval = 0.5;
    bool live = true;

    int flames = 4;
    int pits = 3;
    int mounds = 5;

    std::string line;

    while (std::getline(config, line)){
        if (line.find_first_not_of(" \t\r") ==
            std::string::npos){
            continue;
        }

        std::stringstream ss(line);
        std::string key;

        std::getline(ss, key, ':');

        if (key == "Arena_Size"){
            ss >> rows >> cols;
        }
        else if (key == "Max_Rounds"){
            ss >> maxRounds;
        }
        else if (key == "Sleep_interval"){
            ss >> sleepInterval;
        }
        else if (key == "Game_State_Live"){
            ss >> std::boolalpha >> live;
        }
        else if (key == "Flamethrowers"){
            ss >> flames;
        }
        else if (key == "Pits"){
            ss >> pits;
        }
        else if (key == "Mounds"){
            ss >> mounds;
        }
        else{
            std::cerr << "Unknown setting: " << key << "\n";
            return 1;
        }

        if (ss.fail()){
            std::cerr << "Invalid setting: " << key << "\n";
            return 1;
        }
    }

    if (rows <= 0 || cols <= 0 || maxRounds <= 0 ||
        !std::isfinite(sleepInterval) || sleepInterval < 0 ||
        flames < 0 || pits < 0 || mounds < 0){
        std::cerr << "Invalid configuration.\n";
        return 1;
    }

    try{
        Arena arena(rows, cols);

        arena.setGameSettings(live, sleepInterval);

        // Optional circular battlefield
        if (argc > 2 && std::string(argv[2]) == "--circle"){
            arena.Circle();
        }

        arena.randomPlaceMent(mounds, 'M');
        arena.randomPlaceMent(pits, 'P');
        arena.randomPlaceMent(flames, 'F');

        arena.loadRobot();
        arena.spawnRobots();

        if (arena.livingRobots() < 2){
            std::cerr << "At least two robots are required.\n";
            return 1;
        }

        for (int round = 0;
             round < maxRounds && arena.livingRobots() > 1;
             round++){

            if (live){
                std::cout << "\n========== ROUND "
                          << round + 1
                          << " ==========\n";
            }

            arena.runRound();
        }

        arena.displayBoard();
        arena.announceWinner();
    }
    catch (const std::exception& error){
        std::cerr << error.what() << "\n";
        return 1;
    }

    return 0;
}