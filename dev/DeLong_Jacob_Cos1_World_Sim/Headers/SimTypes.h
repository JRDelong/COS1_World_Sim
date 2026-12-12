#pragma once

#include <string>
#include <unordered_map>
#include "WorldData.h"

enum class AgentGoal {
    Forage,
    Farm,
    Expand,
    Trade,
    Fortify,
    Raid
};

enum class EventCategory {
    Civilization,
    Conflict,
    Nature,
    WorldLaw,
    Achievement
};

enum class PersonalityArchetype {
    Standard,
    Condescending, 
    Belligerent,   
    Chaotic      
};

struct Sector {
    int id = 0;
    std::string name;
    BiomeType biome = BiomeType::Plains;
    int foodSupply = 0;
    int materialSupply = 0;
    int ownerAgentId = -1;
};

struct Agent {
    int id = 0;
    std::string name;
    std::string species;
    BiomeType preferredBiome = BiomeType::Plains;
    PersonalityArchetype personality = PersonalityArchetype::Standard;

    int population = 20;
    int food = 40;
    int materials = 20;
    int aggression = 30;
    int adaptability = 50;

    int boozeSupply = 10;      
    int grudgeCount = 0;       
    int catastropheChance = 5;  

    int homeSectorId = -1;
    int targetSectorId = -1;
    AgentGoal currentGoal = AgentGoal::Forage;

    int foodBonus = 0;
    int materialBonus = 0;
    int tradeBonus = 0;
    int combatBonus = 0;
    std::string bonusSummary;

    bool hasGuidance = false;
    AgentGoal suggestedGoal = AgentGoal::Forage;

    int ticksSinceLastCrisis = 99;
    int lastAttackerId = -1;
    std::unordered_map<int, int> relations;
};

struct WorldModifier {
    std::string id;
    std::string name;
    std::string description;
    bool isPermanent = false;
    int remainingTicks = 0;

    int foodRegenDelta = 0;
    int materialRegenDelta = 0;
    int aggressionDriftDelta = 0;
    int tradeBonusDelta = 0;
    int harmonyBonusDelta = 0;
    int costOP = 0;
};

struct SimEvent {
    int tick = 0;
    EventCategory category = EventCategory::Civilization;
    std::string message;
};

