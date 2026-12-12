#pragma once

#include <string>
#include <unordered_map>
#include <vector>

struct Profile {
    int dataVersion = 1;
    std::string profileName;
    int chapter = 1;
    std::vector<std::string> unlockedAchievements;
    std::unordered_map<std::string, bool> progressFlags;
};
