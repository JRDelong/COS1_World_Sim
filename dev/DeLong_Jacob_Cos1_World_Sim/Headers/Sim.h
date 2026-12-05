#pragma once

#include "LifeEventSystem.h"
#include "WorldData.h"
#include <string>
#include <unordered_map>
#include <vector>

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

struct Sector {
    int id = 0;
    std::string name;
    BiomeType biome = BiomeType::Plains;
    int foodSupply = 50;
    int materialSupply = 50;
    int ownerAgentId = -1;
};

struct Agent {
    int id = 0;
    std::string name;
    std::string species;
    BiomeType preferredBiome = BiomeType::Plains;

    int population = 20;
    int food = 40;
    int materials = 20;
    int aggression = 30;
    int adaptability = 50;
    int homeSectorId = 0;

    int foodBonus = 0;
    int materialBonus = 0;
    int tradeBonus = 0;
    int combatBonus = 0;
    std::string bonusSummary;

    AgentGoal currentGoal = AgentGoal::Forage;
    int targetSectorId = -1;

    bool hasGuidance = false;
    AgentGoal suggestedGoal = AgentGoal::Farm;

    std::unordered_map<int, int> relations;
    int lastAttackerId = -1;
    int ticksSinceLastCrisis = 99;
    int starvationTicks = 0;
};

struct WorldModifier {
    std::string id;
    std::string name;
    std::string description;
    bool isPermanent = true;
    int remainingTicks = -1;

    int foodRegenDelta = 0;
    int materialRegenDelta = 0;
    int aggressionDriftDelta = 0;
    int tradeBonusDelta = 0;
    int harmonyBonusDelta = 0;
};

struct SimEvent {
    int tick = 0;
    EventCategory category = EventCategory::Civilization;
    std::string message;
};

class Sim {
public:
    Sim();

    void AdvanceTicks(int tickCount, Overseer* overseer = nullptr);
    void StepSingleTick(Overseer* overseer = nullptr);
    void EvaluateMilestones(Overseer* overseer);

    void ProcessPopulationLifecycle(Agent& agent);
    void ApplyRaidCasualties(Agent& attacker, Agent& defender, int sectorDefenseBonus);
    void HandleCivilizationExtinction(Agent& agent);

    void AddSector(const std::string& name, BiomeType biome, int food, int materials);
    void AddAgent(const std::string& name,
        const std::string& species,
        BiomeType preferredBiome,
        int startSectorId,
        int startingAggression = 30,
        int startingAdaptability = 50,
        int foodBonus = 0,
        int materialBonus = 0,
        int tradeBonus = 0,
        int combatBonus = 0,
        const std::string& bonusSummary = "",
        Overseer* overseer = nullptr);

    int CalculatePopulationCap(const Agent& agent) const;

    void ApplyWorldModifier(const WorldModifier& modifier);
    bool HasActiveModifier(const std::string& modifierId) const;
    bool SuggestAgentGoal(int agentId, AgentGoal goal);

    bool HasAnySector() const;
    bool HasAnyAgent() const;
    int GetCurrentTick() const;
    const std::vector<Sector>& GetSectors() const;
    const std::vector<Agent>& GetAgents() const;
    const std::vector<WorldModifier>& GetActiveModifiers() const;
    const AchievementTracker& GetAchievements() const;
    std::vector<SimEvent> GetRecentEvents(int maxCount) const;
    int GetRelation(const Agent& a, int otherId) const;

    static std::string GoalToString(AgentGoal goal);
    static std::string CategoryTag(EventCategory cat);

private:
    int currentTick = 0;
    int totalExpansions = 0;
    int totalTrades = 0;
    int totalRaids = 0;
    int totalAdaptations = 0;

    std::vector<Sector> sectors;
    std::vector<Agent> agents;
    std::vector<WorldModifier> activeModifiers;
    std::vector<SimEvent> eventLog;
    AchievementTracker achievements;
    LifeEventSystem lifeEventSystem;

    void UpdateModifiers();
    void UpdateResources();
    void EvaluateAgentNeeds(Agent& agent);
    void ExecuteAgentAction(Agent& agent);
    void UpdatePopulationAndTraits(Agent& agent);
    void ProcessInterFactionReactions();
    void ProcessAchievements(Overseer* overseer);

    void ModifyRelation(Agent& a, Agent& b, int delta);
    bool TryApplyGuidance(Agent& agent);
    int ComputeDeterministicRoll(int salt) const;
    int GetTotalFoodRegenMod() const;
    int GetTotalMaterialRegenMod() const;
    int GetTotalAggressionDriftMod() const;
    int GetTotalTradeBonusMod() const;
    int GetTotalHarmonyMod() const;
    int CalculateBiomeHarmony(const Agent& agent, const Sector& sector) const;
    void LogEvent(EventCategory category, const std::string& text);
    int ClampValue(int value, int minVal, int maxVal) const;
};








