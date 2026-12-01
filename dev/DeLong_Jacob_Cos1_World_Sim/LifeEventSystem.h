#pragma once

#include <random>
#include <string>
#include <unordered_map>

struct LifeEventResult {
    bool occurred = false;
    std::string message;


    int populationDelta = 0;
    int foodDelta = 0;
    int materialsDelta = 0;
    int aggressionDelta = 0;
};

class LifeEventSystem {
public:
    LifeEventSystem();

    LifeEventResult TryGenerateEvent(
        int currentTick,
        int agentId,
        const std::string& civilizationName,
        const std::string& speciesName,
        const std::string& sectorName,
        const std::string& biomeName,
        int population,
        int food,
        int materials,
        int aggression
    );

private:
    std::mt19937 randomEngine;
    std::unordered_map<int, int> nextAllowedEventTick;

    int RandomInt(int minimum, int maximum);
    bool ContainsIgnoreCase(const std::string& value, const std::string& search) const;
};


