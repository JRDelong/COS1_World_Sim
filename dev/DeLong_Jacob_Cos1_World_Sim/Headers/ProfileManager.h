#pragma once

#include "Profile.h"
#include <string>
#include <vector>

class ProfileManager {
public:
    explicit ProfileManager(const std::string& saveDirectory = "saves");

    std::vector<std::string> ListProfiles() const;
    bool SaveProfile(const Profile& profile) const;
    bool LoadProfile(const std::string& profileName, Profile& outProfile) const;
    bool ProfileExists(const std::string& profileName) const;

private:
    std::string m_saveDir;
    std::string BuildFilePath(const std::string& profileName) const;
};

