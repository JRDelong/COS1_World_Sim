#pragma once

#include "Profile.h"
#include "ProfileManager.h"

namespace ProfileUI {
    bool HandleProfileSelectionMenu(ProfileManager& profileMgr, Profile& activeProfile, bool& hasProfile);
}
