#pragma once

#include <string>
#include "SimTypes.h"
#include "WorldData.h"

namespace SimUtils {
    int ClampValue(int value, int minVal, int maxVal);
    int ComputeDeterministicRoll(int currentTick, int salt);
    int CalculateBiomeHarmony(const Agent& agent, const Sector& sector, int harmonyMod);
    std::string GoalToString(AgentGoal goal);
    std::string CategoryTag(EventCategory cat);
}
