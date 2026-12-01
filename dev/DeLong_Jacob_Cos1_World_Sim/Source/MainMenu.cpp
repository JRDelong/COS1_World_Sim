#include "MainMenu.h"

std::string MainMenu::GetTitle() {
    return "WORLD OVERSEER";
}

std::string MainMenu::GetSubtitle() {
    return "Indirect Simulation & Chronicle";
}

std::vector<std::string> MainMenu::GetMainOptions() {
    std::vector<std::string> options;
    options.push_back("Singleplayer");
    options.push_back("Multiplayer");
    options.push_back("Options");
    options.push_back("Exit");
    return options;
}

std::vector<std::string> MainMenu::GetSingleplayerOptions() {
    std::vector<std::string> options;
    options.push_back("Start New World Observation");
    options.push_back("Load Saved World (Coming Soon)");
    options.push_back("Back to Main Menu");
    return options;
}

std::vector<std::string> MainMenu::GetMultiplayerOptions() {
    std::vector<std::string> options;
    options.push_back("Host Shared Pantheon World (Coming Soon)");
    options.push_back("Join Shared Pantheon World (Coming Soon)");
    options.push_back("Local Hotseat Overseers (Coming Soon)");
    options.push_back("Back to Main Menu");
    return options;
}

std::vector<std::string> MainMenu::GetOptionsList(const GameSettings& settings) {
    std::vector<std::string> options;
    options.push_back("Chronicle Log Lines Shown : " + std::to_string(settings.defaultEventLogCount));
    options.push_back("Fast-Forward [F] Step     : " + std::to_string(settings.fastForwardStep) + " ticks");
    options.push_back("Reset Options to Default");
    options.push_back("Back to Main Menu");
    return options;
}

void MainMenu::CycleLogCount(GameSettings& settings) {
    if (settings.defaultEventLogCount == 10) {
        settings.defaultEventLogCount = 15;
    }
    else if (settings.defaultEventLogCount == 15) {
        settings.defaultEventLogCount = 20;
    }
    else {
        settings.defaultEventLogCount = 10;
    }
}

void MainMenu::CycleFastForwardStep(GameSettings& settings) {
    if (settings.fastForwardStep == 10) {
        settings.fastForwardStep = 25;
    }
    else if (settings.fastForwardStep == 25) {
        settings.fastForwardStep = 50;
    }
    else {
        settings.fastForwardStep = 10;
    }
}

