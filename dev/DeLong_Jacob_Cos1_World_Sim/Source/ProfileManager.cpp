#include "ProfileManager.h"
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

ProfileManager::ProfileManager(const std::string& saveDirectory)
    : m_saveDir(saveDirectory) {
    if (!m_saveDir.empty() && !fs::exists(m_saveDir)) {
        fs::create_directories(m_saveDir);
    }
}

std::string ProfileManager::BuildFilePath(const std::string& profileName) const {
    if (m_saveDir.empty()) {
        return profileName + ".psv";
    }
    return (fs::path(m_saveDir) / (profileName + ".psv")).string();
}

bool ProfileManager::ProfileExists(const std::string& profileName) const {
    return fs::exists(BuildFilePath(profileName));
}

std::vector<std::string> ProfileManager::ListProfiles() const {
    std::vector<std::string> names;
    if (!fs::exists(m_saveDir) || !fs::is_directory(m_saveDir)) {
        return names;
    }

    for (const auto& entry : fs::directory_iterator(m_saveDir)) {
        if (entry.is_regular_file() && entry.path().extension() == ".psv") {
            names.push_back(entry.path().stem().string());
        }
    }
    return names;
}

bool ProfileManager::SaveProfile(const Profile& profile) const {
    if (profile.profileName.empty()) {
        return false;
    }

    std::ofstream out(BuildFilePath(profile.profileName));
    if (!out.is_open()) {
        return false;
    }

    out << "version=" << profile.dataVersion << "\n";
    out << "name=" << profile.profileName << "\n";
    out << "chapter=" << profile.chapter << "\n";

    out << "achievements=";
    for (std::size_t i = 0; i < profile.unlockedAchievements.size(); ++i) {
        if (i > 0) {
            out << ",";
        }
        out << profile.unlockedAchievements[i];
    }
    out << "\n";

    out << "flags=";
    bool firstFlag = true;
    for (const auto& pair : profile.progressFlags) {
        if (!firstFlag) {
            out << ",";
        }
        out << pair.first << ":" << (pair.second ? 1 : 0);
        firstFlag = false;
    }
    out << "\n";

    return static_cast<bool>(out);
}

bool ProfileManager::LoadProfile(const std::string& profileName, Profile& outProfile) const {
    std::ifstream in(BuildFilePath(profileName));
    if (!in.is_open()) {
        return false;
    }

    Profile loaded;
    loaded.profileName = profileName;

    std::string line;
    while (std::getline(in, line)) {
        std::size_t eqPos = line.find('=');
        if (eqPos == std::string::npos) {
            continue;
        }

        std::string key = line.substr(0, eqPos);
        std::string value = line.substr(eqPos + 1);

        if (key == "version") {
            loaded.dataVersion = std::stoi(value);
        }
        else if (key == "name") {
            loaded.profileName = value;
        }
        else if (key == "chapter") {
            loaded.chapter = std::stoi(value);
        }
        else if (key == "achievements" && !value.empty()) {
            std::stringstream ss(value);
            std::string item;
            while (std::getline(ss, item, ',')) {
                if (!item.empty()) {
                    loaded.unlockedAchievements.push_back(item);
                }
            }
        }
        else if (key == "flags" && !value.empty()) {
            std::stringstream ss(value);
            std::string entry;
            while (std::getline(ss, entry, ',')) {
                std::size_t colonPos = entry.find(':');
                if (colonPos != std::string::npos) {
                    std::string flagKey = entry.substr(0, colonPos);
                    bool flagVal = (entry.substr(colonPos + 1) == "1");
                    loaded.progressFlags[flagKey] = flagVal;
                }
            }
        }
    }

    outProfile = loaded;
    return true;
}
