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

    bool appRunning = true;
    bool inSingleplayer = false;
    bool hasActiveProfile = false;

    while (appRunning) {
        while (!inSingleplayer && appRunning) {
            ConsoleUI::ClearScreen();
            ConsoleUI::PrintHeader("WORLD KEEPER - MAIN MENU");
            std::cout << "  [1] Singleplayer\n";
            std::cout << "  [2] Multiplayer (Coming Soon)\n";
            std::cout << "  [0] Exit Application\n\n";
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
                inSingleplayer = true;
                break;
            }
            case 2: {
                ConsoleUI::PauseWithMessage("Multiplayer is not yet available.");
                break;
            }
            case 0: {
                appRunning = false;
                std::cout << "\n  Shutting down...\n";
                break;
            }
            default: {
                ConsoleUI::PauseWithMessage("Invalid selection.");
                break;
            }
            }
        }
        while (inSingleplayer && !hasActiveProfile && appRunning) {
            if (!ProfileUI::HandleProfileSelectionMenu(profileManager, activeProfile, hasActiveProfile)) {
                if (!hasActiveProfile) {
                    inSingleplayer = false;
                }
            }
        }
        while (inSingleplayer && hasActiveProfile && appRunning) {
            ConsoleUI::ClearScreen();
            ConsoleUI::PrintHeader("SINGLEPLAYER - OVERSEER HUB");
            std::cout << "  Active Overseer     : " << activeProfile.profileName << "\n";
            std::cout << "  Chapter             : " << activeProfile.chapter << "\n";
            std::cout << "  Lifetime Milestones : " << activeProfile.unlockedAchievements.size() << "\n";
            ConsoleUI::PrintDivider();
            std::cout << "  [1] Start New World (New Game)\n";
            std::cout << "  [2] Load Saved World (Load Game)\n";
            std::cout << "  [3] View New Game Achievements\n";
            std::cout << "  [4] Switch Profile (Save & Log Out)\n";
            std::cout << "  [5] Return to Main Menu\n";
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

                Overseer overseer(1000);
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

                std::string worldFile = "Saves/" + activeProfile.profileName + ".wld";
                if (!simulation.HasSavedWorld() || !simulation.LoadWorldState(worldFile)) {
                    ConsoleUI::PauseWithMessage("No saved world found for " + activeProfile.profileName + ". Start a New World first!");
                    break;
                }

                Overseer overseer(1000);
                Store store;

                ConsoleUI::PauseWithMessage("World restored at Tick " + std::to_string(simulation.GetCurrentTick()) + "!");
                ObserverSession session(simulation, overseer, store, settings);
                session.Run();
                break;
            }
            case 3: {
                ConsoleUI::ClearScreen();
                ConsoleUI::PrintHeader("NEW GAME ACHIEVEMENTS (ALL START LOCKED)");

                AchievementTracker newGameTracker;
                const auto& allAchievements = newGameTracker.GetAll();

                ConsoleUI::PrintWrapped("Note: All achievements reset to [LOCKED] at the start of a new game so you can earn their OP rewards again.", 2);
                ConsoleUI::PrintDivider();

                if (allAchievements.empty()) {
                    ConsoleUI::PrintWrapped("No achievements defined.", 2);
                }
                else {
                    for (const auto& item : allAchievements) {
                        bool earnedOnProfile = false;
                        for (const auto& recorded : activeProfile.unlockedAchievements) {
                            if (recorded == item.id || recorded == item.title) {
                                earnedOnProfile = true;
                                break;
                            }
                        }

                        std::string headerLine = "[LOCKED] " + item.title
                            + " (+" + std::to_string(item.rewardPoints) + " OP)"
                            + (earnedOnProfile ? " [Profile Record: Unlocked Previously]" : "");
                        ConsoleUI::PrintWrapped(headerLine, 2);
                        ConsoleUI::PrintWrapped(item.description, 11);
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
            case 5: {
                profileManager.SaveProfile(activeProfile);
                activeProfile = Profile{};
                hasActiveProfile = false;
                inSingleplayer = false;
                ConsoleUI::PauseWithMessage("Profile saved. Returning to Main Menu...");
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




















