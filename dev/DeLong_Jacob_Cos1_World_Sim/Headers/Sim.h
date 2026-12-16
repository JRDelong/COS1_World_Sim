#pragma once

#include <string>
#include <vector>

#include "LifeEventSystem.h"
#include "Profile.h"
#include "ProfileManager.h"
#include "WorldData.h"
#include "SimTypes.h"

class Sim;

namespace AgentAI {
    bool TryApplyGuidance(Sim& sim, Agent& agent);
    void EvaluateNeeds(Sim& sim, Agent& agent);
    void ExecuteAction(Sim& sim, Agent& agent);
    void UpdatePopulationAndTraits(Sim& sim, Agent& agent);
}

namespace CombatSystem {
    void ResolveRaid(Sim& sim, Agent& attacker, Sector& target);
}

namespace DiplomacySystem {
    void ProcessInterFactionReactions(Sim& sim);
}

namespace PersonalitySystem {
    void OnExpand(Sim& sim, Agent& agent, Sector& target);
    void OnTrade(Sim& sim, Agent& agent, Agent& partner, int tradeBonus);
    void OnFortify(Sim& sim, Agent& agent);
    void ProcessTickUpkeep(Sim& sim, Agent& agent);
}


class Sim {
public:
    Sim();
    explicit Sim(ProfileManager* profileMgr);

    void SetProfileManager(ProfileManager* profileMgr);
    void SetActiveProfile(Profile* profile);
    Profile* GetActiveProfile() const;

    void AdvanceTicks(int tickCount, Overseer* overseer = nullptr);
    void StepSingleTick(Overseer* overseer = nullptr);
    void EvaluateMilestones(Overseer* overseer = nullptr);

    void AddSector(const std::string& name, BiomeType biome, int food, int materials);
    void AddAgent(const std::string& name,
        const std::string& species,
        BiomeType preferredBiome,
        int startSectorId,
        int startingAggression,
        int startingAdaptability,
        int foodBonus,
        int materialBonus,
        int tradeBonus,
        int combatBonus,
        const std::string& bonusSummary,
        Overseer* overseer = nullptr);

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

    void CompleteMilestone(const std::string& flagName, int rewardPoints, Overseer* overseer = nullptr);
    void SaveCurrentProgress() const;
    bool SaveWorldState(const std::string& filePath) const;
    bool LoadWorldState(const std::string& filePath);
    bool HasSavedWorld() const;


    static std::string GoalToString(AgentGoal goal);
    static std::string CategoryTag(EventCategory cat);
    int GetRelation(const Agent& a, int otherId) const;


private:
    friend bool AgentAI::TryApplyGuidance(Sim& sim, Agent& agent);
    friend void AgentAI::EvaluateNeeds(Sim& sim, Agent& agent);
    friend void AgentAI::ExecuteAction(Sim& sim, Agent& agent);
    friend void AgentAI::UpdatePopulationAndTraits(Sim& sim, Agent& agent);
    friend void CombatSystem::ResolveRaid(Sim& sim, Agent& attacker, Sector& target);
    friend void DiplomacySystem::ProcessInterFactionReactions(Sim& sim);
    friend void PersonalitySystem::OnExpand(Sim& sim, Agent& agent, Sector& target);
    friend void PersonalitySystem::OnTrade(Sim& sim, Agent& agent, Agent& partner, int tradeBonus);
    friend void PersonalitySystem::OnFortify(Sim& sim, Agent& agent);
    friend void PersonalitySystem::ProcessTickUpkeep(Sim& sim, Agent& agent);

    int currentTick;
    int totalExpansions;
    int totalTrades;
    int totalRaids;
    int totalAdaptations;

    std::vector<Sector> sectors;
    std::vector<Agent> agents;
    std::vector<WorldModifier> activeModifiers;
    std::vector<SimEvent> eventLog;

    LifeEventSystem lifeEventSystem;
    AchievementTracker achievements;

    ProfileManager* m_profileMgr;
    Profile* m_activeProfile;

    void UpdateModifiers();
    void UpdateResources();
    void ProcessAgentLifeEvent(std::size_t agentIndex);
    void ProcessAchievements(Overseer* overseer);

    int GetTotalFoodRegenMod() const;
    int GetTotalMaterialRegenMod() const;
    int GetTotalAggressionDriftMod() const;
    int GetTotalTradeBonusMod() const;
    int GetTotalHarmonyMod() const;

    void LogEvent(EventCategory category, const std::string& text);
};












