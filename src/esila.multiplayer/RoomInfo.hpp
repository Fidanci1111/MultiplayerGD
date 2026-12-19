#pragma once

#include <string>

struct RoomInfo {
    std::string id;
    std::string playerName;
    std::string levelName;

    int levelID = 1;
    int cubeID = 1;
    int color1 = 0;
    int color2 = 3;
};
