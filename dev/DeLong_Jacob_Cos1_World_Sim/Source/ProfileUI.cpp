#include "ProfileUI.h"
#include "ConsoleUI.h"
#include <iostream>
#include <string>
#include <vector>

namespace {

    bool IsValidProfileName(const std::string& name) {
        if (name.empty()) {
            return false;
        }
        const std::string invalidChars = "<>:\"/\\|?*";
        for (size_t i = 0; i < name.size(); ++i) {
            if (invalidChars.find(name[i]) != std::string::npos) {
                return false;
            }
        }
        return true;
    }

    void RenderProfileDetails(const Profile& activeProfile) {
        ConsoleUI::ClearConsole();
        std::cout << "===============================================\n";
        std::cout << "  PROFILE DETAILS: " << activeProfile.profileName << "\n";
        std::cout << "===============================================\n";
        std::cout << "  Chapter: " << activeProfile.chapter << "\n";
        std::cout << "  Unlocked Achievements (" << activeProfile.unlockedAchievements.size() << "):\n";
        if (activeProfile.unlockedAchievements.empty()) {
            std::cout << "    None yet.\n";
        }
        else {
            for (size_t i = 0; i < activeProfile.unlockedAchievements.size(); ++i) {
                std::cout << "    - " << activeProfile.unlockedAchievements[i] << "\n";
            }
        }
        std::cout << "\n  Progress Flags (" << activeProfile.progressFlags.size() << "):\n";
        if (activeProfile.progressFlags.empty()) {
            std::cout << "    None recorded.\n";
        }
        else {
            for (const auto& pair : activeProfile.progressFlags) {
                std::cout << "    - " << pair.first << ": " << (pair.second ? "Completed" : "Incomplete") << "\n";
            }
        }
        ConsoleUI::PauseForEnter();
    }

}

namespace ProfileUI {

    bool HandleProfileSelectionMenu(ProfileManager& profileMgr, Profile& activeProfile, bool& hasProfile) {
        std::string statusMsg;

        while (true) {
            ConsoleUI::ClearConsole();
            std::vector<std::string> profiles = profileMgr.ListProfiles();

            std::cout << "===============================================\n";
            std::cout << "  OVERSEER PROFILES\n";
            if (hasProfile) {
                std::cout << "  Active: " << activeProfile.profileName
                    << " (Chapter " << activeProfile.chapter
                    << " | Achievements: " << activeProfile.unlockedAchievements.size() << ")\n";
            }
            else {
                std::cout << "  Active: None\n";
            }
            std::cout << "===============================================\n\n";

            if (profiles.empty()) {
                std::cout << "  No saved profiles found.\n\n";
            }
            else {
                std::cout << "  [SAVED PROFILES]\n";
                for (size_t i = 0; i < profiles.size(); ++i) {
                    std::cout << "    [" << (i + 1) << "] " << profiles[i] << "\n";
                }
                std::cout << "\n";
            }

            std::cout << "  [N] Create New Profile\n";
            if (hasProfile) {
                std::cout << "  [I] View Active Profile Details\n";
            }
            std::cout << "  [Q] Back\n";
            std::cout << "-----------------------------------------------\n";
            if (!statusMsg.empty()) {
                std::cout << ">> " << statusMsg << "\n\n";
            }
            std::cout << "Enter profile number to load, [N] for new, or [Q] to return: ";

            std::string input;
            if (!std::getline(std::cin, input) || input == "q" || input == "Q") {
                return hasProfile;
            }

            if (input == "n" || input == "N") {
                std::cout << "\nEnter new profile name: ";
                std::string newName;
                if (!std::getline(std::cin, newName)) {
                    return hasProfile;
                }

                if (!IsValidProfileName(newName)) {
                    statusMsg = "Invalid profile name. Avoid empty names or characters <>:\"/\\|?*";
                    continue;
                }

                if (profileMgr.ProfileExists(newName)) {
                    statusMsg = "Profile '" + newName + "' already exists.";
                    continue;
                }

                Profile created;
                created.profileName = newName;
                created.chapter = 1;

                if (profileMgr.SaveProfile(created)) {
                    activeProfile = created;
                    hasProfile = true;
                    statusMsg = "Created and loaded profile '" + activeProfile.profileName + "'.";
                }
                else {
                    statusMsg = "Failed to save new profile file.";
                }
                continue;
            }

            if ((input == "i" || input == "I") && hasProfile) {
                RenderProfileDetails(activeProfile);
                statusMsg.clear();
                continue;
            }

            int choice = 0;
            if (ConsoleUI::TryParseChoice(input, 1, static_cast<int>(profiles.size()), choice)) {
                Profile loaded;
                if (profileMgr.LoadProfile(profiles[static_cast<std::size_t>(choice - 1)], loaded)) {
                    activeProfile = loaded;
                    hasProfile = true;
                    statusMsg = "Loaded profile '" + activeProfile.profileName + "'.";
                }
                else {
                    statusMsg = "Failed to load selected profile.";
                }
            }
            else {
                statusMsg = "Invalid selection.";
            }
        }
    }

}
