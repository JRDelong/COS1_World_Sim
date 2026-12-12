#include "SimUtils.h"
#include "DiplomacySystem.h"

namespace SimUtils {

    int ClampValue(int value, int minVal, int maxVal) {
        if (value < minVal) return minVal;
        if (value > maxVal) return maxVal;
        return value;
    }

    int ComputeDeterministicRoll(int currentTick, int salt) {
        unsigned int seed = static_cast<unsigned int>(
            (currentTick + 1) * 1103515245u + (salt + 7) * 12345u
            );
        return static_cast<int>((seed >> 16) % 100u);
    }

    int CalculateBiomeHarmony(const Agent& agent, const Sector& sector, int harmonyMod) {
        int baseHarmony = (agent.preferredBiome == sector.biome)
            ? 30
            : (-20 + (agent.adaptability / 5));
        return baseHarmony + harmonyMod;
    }

    std::string GoalToString(AgentGoal goal) {
        switch (goal) {
        case AgentGoal::Forage:  return "Foraging";
        case AgentGoal::Farm:    return "Farming";
        case AgentGoal::Expand:  return "Expanding";
        case AgentGoal::Trade:   return "Trading";
        case AgentGoal::Fortify: return "Fortifying";
        case AgentGoal::Raid:    return "Raiding";
        }
        return "Idle";
    }

    std::string CategoryTag(EventCategory cat) {
        switch (cat) {
        case EventCategory::Civilization: return "[CIV] ";
        case EventCategory::Conflict:     return "[WAR] ";
        case EventCategory::Nature:       return "[NAT] ";
        case EventCategory::WorldLaw:     return "[LAW] ";
        case EventCategory::Achievement:  return "[ACH] ";
        }
        return "[LOG] ";
    }
}
