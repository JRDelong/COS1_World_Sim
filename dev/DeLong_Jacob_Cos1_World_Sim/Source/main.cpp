#include <iostream>
#include <string>
#include <vector>

#include "ConsoleUI.h"
#include "MainMenu.h"
#include "ObserverSession.h"
#include "Profile.h"
#include "ProfileManager.h"
#include "ProfileUI.h"
#include "Sim.h"
#include "Store.h"
#include "StoreUI.h"

int main() {
    ProfileManager profileManager;
    Profile activeProfile;
    GameSettings settings;
    bool hasActiveProfile = false;
    bool appRunning = true;

    while (appRunning) {
        while (!hasActiveProfile && appRunning) {
            if (!ProfileUI::HandleProfileSelectionMenu(profileManager, activeProfile, hasActiveProfile)) {
                if (!hasActiveProfile) {
                    appRunning = false;
                }
            }
        }
        while (hasActiveProfile && appRunning) {
            ConsoleUI::ClearScreen();
            ConsoleUI::PrintHeader("WORLD SIMULATION - MAIN MENU");
            std::cout << "  Active Overseer : " << activeProfile.profileName << "\n";
            std::cout << "  Chapter         : " << activeProfile.chapter << "\n";
            std::cout << "  Achievements    : " << activeProfile.unlockedAchievements.size() << "\n";
            ConsoleUI::PrintDivider();
            std::cout << "  [1] Start New World (New Game)\n";
            std::cout << "  [2] Continue Profile Session (Load Game)\n";
            std::cout << "  [3] View Profile Achievements\n";
            std::cout << "  [4] Switch Profile (Save & Log Out)\n";
            std::cout << "  [0] Save & Exit Application\n\n";
            std::cout << "  Select an option: ";

            std::string input;
            std::getline(std::cin, input);

            int choice = -1;
            if (!ConsoleUI::TryParseChoice(input, choice)) {
                ConsoleUI::PauseWithMessage("Invalid input. Please enter a number.");
                continue;
            }

            switch (choice) {
            case 1: {
                activeProfile.chapter = 1;
                activeProfile.progressFlags.clear();

                Sim simulation(&profileManager);
                simulation.SetActiveProfile(&activeProfile);

                Overseer overseer{};
                Store store;

                if (StoreUI::RunGenesisBiomes(simulation, overseer, store) &&
                    StoreUI::RunGenesisRaces(simulation, overseer, store)) {
                    simulation.SaveCurrentProgress();

                    ObserverSession session(simulation, overseer, store, settings);
                    session.Run();
                }
                break;
            }
            case 2: {
                Sim simulation(&profileManager);
                simulation.SetActiveProfile(&activeProfile);

                Overseer overseer{};
                Store store;

                if (StoreUI::RunGenesisBiomes(simulation, overseer, store) &&
                    StoreUI::RunGenesisRaces(simulation, overseer, store)) {
                    simulation.SaveCurrentProgress();

                    ObserverSession session(simulation, overseer, store, settings);
                    session.Run();
                }
                break;
            }
            case 3: {
                ConsoleUI::ClearScreen();
                ConsoleUI::PrintHeader("UNLOCKED ACHIEVEMENTS");
                if (activeProfile.unlockedAchievements.empty()) {
                    std::cout << "  No achievements unlocked yet.\n";
                }
                else {
                    for (const auto& ach : activeProfile.unlockedAchievements) {
                        std::cout << "  * " << ach << "\n";
                    }
                }
                ConsoleUI::PauseWithMessage();
                break;
            }
            case 4: {
                profileManager.SaveProfile(activeProfile);
                activeProfile = Profile{};
                hasActiveProfile = false;
                ConsoleUI::PauseWithMessage("Profile saved. Returning to profile selection...");
                break;
            }
            case 0: {
                profileManager.SaveProfile(activeProfile);
                appRunning = false;
                std::cout << "\n  Progress saved. Shutting down...\n";
                break;
            }
            default: {
                ConsoleUI::PauseWithMessage("Invalid selection.");
                break;
            }
            }
        }
    }
    return 0;
}















