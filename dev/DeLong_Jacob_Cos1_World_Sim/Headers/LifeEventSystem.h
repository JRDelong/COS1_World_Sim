#pragma once

#include <string>

struct LifeEventResult {
    bool occurred = false;
    std::string message;
    int populationDelta = 0;
    int foodDelta = 0;
    int materialsDelta = 0;
    int aggressionDelta = 0;
    bool triggersCrisis = false;
};

class LifeEventSystem {
public:
    LifeEventResult TryGenerateEvent(
        int currentTick,
        int agentId,
        const std::string& factionName,
        const std::string& speciesName,
        const std::string& regionName,
        const std::string& biomeName,
        int population,
        int food,
        int materials,
        int aggression,
        int ticksSinceLastCrisis = 99,
        const std::string& currentGoalName = "",
        const std::string& allyName = "",
        const std::string& rivalName = ""
    ) const;

private:
    unsigned int HashState(int tick, int agentId, int pop, int food) const;
};
