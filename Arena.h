#include <iostream>
#include <vector>
#include "RobotBase.h"
#include <cstdlib>
#include <ctime>
#include <filesystem>
#pragma once

class Arena{
    private:
    int m_rows;
    int m_cols;
    std::vector<std::vector<char>> m_board;

    std::vector<RobotBase*> m_robots;
    std::vector<void*> m_handlers;

    bool m_live = true;
    double m_sleepInterval = 0.5;

    public:
    Arena(int rows, int col);
    int getRows() const;
    int getCols() const;
    void displayBoard() const;
    bool isInBounds(int rows, int col) const;
    
    bool placeObsticle(int row, int col, char obstacle);

    void Circle();

    void randomPlaceMent(int amount, char obsticle);

    void loadRobot();
    void spawnRobots();

    void moveRobot(RobotBase* robot, int direction, int distance);

    void robotTurn(RobotBase* robot);

    void runRound();
    std::vector<RadarObj> scanRadar(RobotBase* robot, int direction);

    void damageRobot(RobotBase* robot, int distance);

    void shootRobot(RobotBase* robot, int shot_row, int shot_col);
    std::vector<std::vector<char>> m_terrain;
    
    int livingRobots() const;
    void announceWinner() const;

    void setGameSettings(bool live, double sleepInterval);

    ~Arena();

    Arena(const Arena&) = delete;
    Arena& operator=(const Arena&) = delete;


};