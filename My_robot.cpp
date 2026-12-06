#include "RobotBase.h"

class my_robot: public RobotBase{
    private:
    bool target_found = false;
    int target_row = -1;
    int target_col = -1;

};