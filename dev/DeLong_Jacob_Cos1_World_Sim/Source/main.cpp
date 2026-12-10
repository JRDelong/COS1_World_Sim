#include "ConsoleUI.h"
#include "StoreUI.h"
#include "MainMenu.h"
#include "ObserverSession.h"
#include "Profile.h"
#include "ProfileManager.h"
#include "ProfileUI.h"
#include "Sim.h"
#include "Store.h"
#include <iostream>
#include <string>
#include "AgentAI.h"
#include "WorldData.h"
namespace {

    void HandleSingleplayerMenu(const GameSettings& settings,
        ProfileManager& profileMgr,
        Profile& activeProfile,
        bool& hasProfile) {
        while (true) {
            std::string sub = hasProfile
                ? ("Profile: " + activeProfile.profileName + " (Ch. " + std::to_string(activeProfile.chapter) + ")")
                : "Profile: None Selected";

            ConsoleUI::PrintBoxMenu("SINGLEPLAYER", sub, MainMenu::GetSingleplayerOptions());
            std::string choice;
            if (!std::getline(std::cin, choice)) {
                return;
            }

            if (choice == "1") {
                if (!hasProfile && !ProfileUI::HandleProfileSelectionMenu(profileMgr, activeProfile, hasProfile)) {
                    continue;
                }

                Overseer overseer(1000);
                Store store;
                Sim sim(&profileMgr);
                sim.SetActiveProfile(&activeProfile);

                if (GenesisUI::RunGenesisBiomes(sim, overseer, store) &&
                    GenesisUI::RunGenesisRaces(sim, overseer, store)) {
                    sim.CompleteMilestone("first_world_created", 0, &overseer);
                    ObserverSession session(sim, overseer, store, settings);
                    session.Run();
                    sim.SaveCurrentProgress();
                }
            }
            else if (choice == "2") {
                ProfileUI::HandleProfileSelectionMenu(profileMgr, activeProfile, hasProfile);
            }
            else if (choice == "3" || choice == "q" || choice == "Q") {
                return;
            }
        }
    }

    void HandleMultiplayerMenu() {
        while (true) {
            ConsoleUI::PrintBoxMenu("MULTIPLAYER", "", MainMenu::GetMultiplayerOptions());
            std::string choice;
            if (!std::getline(std::cin, choice)) {
                return;
            }

            if (choice == "1" || choice == "2" || choice == "3") {
                ConsoleUI::ClearConsole();
                std::cout << "===============================================\n";
                std::cout << "  MULTIPLAYER PLACEHOLDER\n";
                std::cout << "===============================================\n";
                std::cout << "  [Placeholder] Shared Pantheon worlds coming soon.\n";
                ConsoleUI::PauseForEnter();
            }
            else if (choice == "4" || choice == "q" || choice == "Q") {
                return;
            }
        }
    }

    void HandleOptionsMenu(GameSettings& settings) {
        while (true) {
            ConsoleUI::PrintBoxMenu("OPTIONS", "", MainMenu::GetOptionsList(settings));
            std::string choice;
            if (!std::getline(std::cin, choice)) {
                return;
            }

            if (choice == "1") {
                MainMenu::CycleLogCount(settings);
            }
            else if (choice == "2") {
                MainMenu::CycleFastForwardStep(settings);
            }
            else if (choice == "3") {
                settings = GameSettings();
            }
            else if (choice == "4" || choice == "q" || choice == "Q") {
                return;
            }
        }
    }
}

int main() {
    GameSettings settings;
    ProfileManager profileMgr("saves");
    Profile activeProfile;
    bool hasProfile = false;

    while (true) {
        std::string subtitle = MainMenu::GetSubtitle() +
            (hasProfile ? ("  |  Profile: " + activeProfile.profileName) : "  |  Profile: None");

        ConsoleUI::PrintBoxMenu(MainMenu::GetTitle(), subtitle, MainMenu::GetMainOptions());
        std::string choice;
        if (!std::getline(std::cin, choice)) {
            break;
        }

        if (choice == "1") {
            HandleSingleplayerMenu(settings, profileMgr, activeProfile, hasProfile);
        }
        else if (choice == "2") {
            HandleMultiplayerMenu();
        }
        else if (choice == "3") {
            HandleOptionsMenu(settings);
        }
        else if (choice == "4" || choice == "q" || choice == "Q") {
            if (hasProfile) {
                profileMgr.SaveProfile(activeProfile);
            }
            break;
        }
    }

    return 0;
}










