#pragma once

#include <string>
#include <vector>

struct GameSettings {
    int defaultEventLogCount = 10;
    int fastForwardStep = 10;
};

class MainMenu {
public:
    static std::string GetTitle();
    static std::string GetSubtitle();
    static std::vector<std::string> GetMainOptions();
    static std::vector<std::string> GetSingleplayerOptions();
    static std::vector<std::string> GetMultiplayerOptions();
    static std::vector<std::string> GetOptionsList(const GameSettings& settings);

    static void CycleLogCount(GameSettings& settings);
    static void CycleFastForwardStep(GameSettings& settings);
};



