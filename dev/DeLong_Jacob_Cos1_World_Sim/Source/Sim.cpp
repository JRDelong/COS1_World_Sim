#include "Sim.h"
#include "SimUtils.h"
#include "WorldData.h"
#include <algorithm>
#include "AgentAI.h"
#include "DiplomacySystem.h"

Sim::Sim()
    : currentTick(0),
    totalExpansions(0),
    totalTrades(0),
    totalRaids(0),
    totalAdaptations(0),
    m_profileMgr(nullptr),
    m_activeProfile(nullptr) {
}

Sim::Sim(ProfileManager* profileMgr)
    : currentTick(0),
    totalExpansions(0),
    totalTrades(0),
    totalRaids(0),
    totalAdaptations(0),
    m_profileMgr(profileMgr),
    m_activeProfile(nullptr) {
}

void Sim::SetProfileManager(ProfileManager* profileMgr) {
    m_profileMgr = profileMgr;
}

void Sim::SetActiveProfile(Profile* profile) {
    m_activeProfile = profile;
}

Profile* Sim::GetActiveProfile() const {
    return m_activeProfile;
}

void Sim::AdvanceTicks(int tickCount, Overseer* overseer) {
    if (tickCount <= 0) {
        return;
    }

    for (int i = 0; i < tickCount; ++i) {
        StepSingleTick(overseer);
    }
}

void Sim::StepSingleTick(Overseer* overseer) {
    ++currentTick;

    UpdateModifiers();
    UpdateResources();

    const int aggressionDrift = GetTotalAggressionDriftMod();

    for (std::size_t i = 0; i < agents.size(); ++i) {
        Agent& agent = agents[i];

        if (agent.population <= 0) {
            continue;
        }

        ++agent.ticksSinceLastCrisis;

        if (aggressionDrift != 0) {
            agent.aggression = SimUtils::ClampValue(agent.aggression + aggressionDrift, 0, 100);
        }

        AgentAI::EvaluateNeeds(*this, agent);
        AgentAI::ExecuteAction(*this, agent);
        AgentAI::UpdatePopulationAndTraits(*this, agent);

        if (agent.population > 0) {
            ProcessAgentLifeEvent(i);
        }
    }

    DiplomacySystem::ProcessInterFactionReactions(*this);
    ProcessAchievements(overseer);
}

int Sim::GetRelation(const Agent& a, int otherId) const {
    return DiplomacySystem::GetRelation(a, otherId);
}

void Sim::ProcessAgentLifeEvent(std::size_t agentIndex) {
    Agent& agent = agents[agentIndex];

    if (agent.homeSectorId < 0 || agent.homeSectorId >= static_cast<int>(sectors.size())) {
        return;
    }

    std::string strongestAlly;
    int bestAllyRel = 34;
    std::string worstRival;
    int worstRivalRel = -24;

    for (std::size_t other = 0; other < agents.size(); ++other) {
        if (other == agentIndex || agents[other].population <= 0) {
            continue;
        }
        int rel = DiplomacySystem::GetRelation(agent, agents[other].id);
        if (rel > bestAllyRel) {
            bestAllyRel = rel;
            strongestAlly = agents[other].name;
        }
        if (rel < worstRivalRel) {
            worstRivalRel = rel;
            worstRival = agents[other].name;
        }
    }

    const Sector& home = sectors[static_cast<std::size_t>(agent.homeSectorId)];

    LifeEventResult event = lifeEventSystem.TryGenerateEvent(
        currentTick,
        agent.id,
        agent.name,
        agent.species,
        home.name,
        WorldCatalog::BiomeToString(home.biome),
        agent.population,
        agent.food,
        agent.materials,
        agent.aggression,
        agent.ticksSinceLastCrisis,
        SimUtils::GoalToString(agent.currentGoal),
        strongestAlly,
        worstRival
    );

    if (!event.occurred) {
        return;
    }

    agent.population = SimUtils::ClampValue(agent.population + event.populationDelta, 0, 10000);
    agent.food = std::max(0, agent.food + event.foodDelta);
    agent.materials = std::max(0, agent.materials + event.materialsDelta);
    agent.aggression = SimUtils::ClampValue(agent.aggression + event.aggressionDelta, 0, 100);

    if (event.triggersCrisis) {
        agent.ticksSinceLastCrisis = 0;
    }

    LogEvent(EventCategory::Civilization, event.message);

    if (agent.population <= 0) {
        LogEvent(
            EventCategory::Civilization,
            agent.name + " (" + agent.species + ") has perished following a difficult period."
        );

        for (std::size_t s = 0; s < sectors.size(); ++s) {
            if (sectors[s].ownerAgentId == agent.id) {
                sectors[s].ownerAgentId = -1;
            }
        }
    }
}

void Sim::EvaluateMilestones(Overseer* overseer) {
    ProcessAchievements(overseer);
}

void Sim::AddSector(const std::string& name, BiomeType biome, int food, int materials) {
    Sector newSector;
    newSector.id = static_cast<int>(sectors.size());
    newSector.name = name;
    newSector.biome = biome;
    newSector.foodSupply = SimUtils::ClampValue(food, 0, 500);
    newSector.materialSupply = SimUtils::ClampValue(materials, 0, 500);
    newSector.ownerAgentId = -1;
    sectors.push_back(newSector);

    LogEvent(EventCategory::Nature, "A new region formed in the world: " + name + ".");
}

void Sim::AddAgent(const std::string& name,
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
    Overseer* overseer) {
    if (startSectorId < 0 || startSectorId >= static_cast<int>(sectors.size())) {
        return;
    }
    if (sectors[static_cast<std::size_t>(startSectorId)].ownerAgentId != -1) {
        return;
    }

    Agent newAgent;
    newAgent.id = static_cast<int>(agents.size());
    newAgent.name = name;
    newAgent.species = species;
    newAgent.preferredBiome = preferredBiome;
    newAgent.population = 20;
    newAgent.food = 40;
    newAgent.materials = 20;
    newAgent.aggression = SimUtils::ClampValue(startingAggression, 0, 100);
    newAgent.adaptability = SimUtils::ClampValue(startingAdaptability, 0, 100);
    newAgent.homeSectorId = startSectorId;
    newAgent.foodBonus = foodBonus;
    newAgent.materialBonus = materialBonus;
    newAgent.tradeBonus = tradeBonus;
    newAgent.combatBonus = combatBonus;
    newAgent.bonusSummary = bonusSummary;
    newAgent.currentGoal = AgentGoal::Forage;
    newAgent.targetSectorId = startSectorId;

    sectors[static_cast<std::size_t>(startSectorId)].ownerAgentId = newAgent.id;
    agents.push_back(newAgent);

    LogEvent(
        EventCategory::Civilization,
        newAgent.name + " (" + newAgent.species + ") arose in " +
        sectors[static_cast<std::size_t>(startSectorId)].name + "."
    );
    ProcessAchievements(overseer);
}

void Sim::ApplyWorldModifier(const WorldModifier& modifier) {
    for (std::size_t i = 0; i < activeModifiers.size(); ++i) {
        if (activeModifiers[i].id == modifier.id) {
            if (!modifier.isPermanent) {
                activeModifiers[i].remainingTicks = modifier.remainingTicks;
                LogEvent(EventCategory::WorldLaw, "World ability renewed: " + modifier.name + ".");
            }
            return;
        }
    }

    activeModifiers.push_back(modifier);

    if (modifier.isPermanent) {
        LogEvent(EventCategory::WorldLaw, "A new World Law was etched into reality: " + modifier.name + ".");
    }
    else {
        LogEvent(
            EventCategory::WorldLaw,
            "World phenomenon began: " + modifier.name + " (" + std::to_string(modifier.remainingTicks) + " ticks)."
        );
    }
}

bool Sim::HasActiveModifier(const std::string& modifierId) const {
    for (std::size_t i = 0; i < activeModifiers.size(); ++i) {
        if (activeModifiers[i].id == modifierId) {
            return true;
        }
    }
    return false;
}

bool Sim::SuggestAgentGoal(int agentId, AgentGoal goal) {
    if (agentId < 0 || agentId >= static_cast<int>(agents.size())) {
        return false;
    }
    Agent& targetAgent = agents[static_cast<std::size_t>(agentId)];
    if (targetAgent.population <= 0) {
        return false;
    }

    targetAgent.hasGuidance = true;
    targetAgent.suggestedGoal = goal;

    LogEvent(
        EventCategory::WorldLaw,
        "The Overseer whispered guidance to " + targetAgent.name + " (" + SimUtils::GoalToString(goal) + ")."
    );

    return true;
}

bool Sim::HasAnySector() const {
    return !sectors.empty();
}

bool Sim::HasAnyAgent() const {
    return !agents.empty();
}

int Sim::GetCurrentTick() const {
    return currentTick;
}

const std::vector<Sector>& Sim::GetSectors() const {
    return sectors;
}

const std::vector<Agent>& Sim::GetAgents() const {
    return agents;
}

const std::vector<WorldModifier>& Sim::GetActiveModifiers() const {
    return activeModifiers;
}

const AchievementTracker& Sim::GetAchievements() const {
    return achievements;
}

std::vector<SimEvent> Sim::GetRecentEvents(int maxCount) const {
    if (maxCount <= 0 || eventLog.empty()) {
        return std::vector<SimEvent>();
    }
    int total = static_cast<int>(eventLog.size());
    int startIdx = (total > maxCount) ? (total - maxCount) : 0;

    std::vector<SimEvent> recent;
    for (int i = startIdx; i < total; ++i) {
        recent.push_back(eventLog[static_cast<std::size_t>(i)]);
    }
    return recent;
}

std::string Sim::GoalToString(AgentGoal goal) {
    return SimUtils::GoalToString(goal);
}

std::string Sim::CategoryTag(EventCategory cat) {
    return SimUtils::CategoryTag(cat);
}

void Sim::UpdateModifiers() {
    for (std::size_t i = 0; i < activeModifiers.size(); ) {
        if (!activeModifiers[i].isPermanent) {
            --activeModifiers[i].remainingTicks;
            if (activeModifiers[i].remainingTicks <= 0) {
                LogEvent(EventCategory::WorldLaw, "World phenomenon faded: " + activeModifiers[i].name + ".");
                activeModifiers.erase(activeModifiers.begin() + static_cast<std::ptrdiff_t>(i));
                continue;
            }
        }
        ++i;
    }
}

void Sim::UpdateResources() {
    int globalFoodMod = GetTotalFoodRegenMod();
    int globalMatMod = GetTotalMaterialRegenMod();

    for (std::size_t i = 0; i < sectors.size(); ++i) {
        int foodRegen = WorldCatalog::GetBaseFoodRegen(sectors[i].biome);
        int matRegen = WorldCatalog::GetBaseMaterialRegen(sectors[i].biome);
        int finalFoodRegen = std::max(0, foodRegen + globalFoodMod);
        int finalMatRegen = std::max(0, matRegen + globalMatMod);
        sectors[i].foodSupply = SimUtils::ClampValue(sectors[i].foodSupply + finalFoodRegen, 0, 500);
        sectors[i].materialSupply = SimUtils::ClampValue(sectors[i].materialSupply + finalMatRegen, 0, 500);
    }
}
void Sim::ProcessAchievements(Overseer* overseer) {
    WorldMilestoneStats stats;
    stats.totalSectors = static_cast<int>(sectors.size());
    stats.totalExpansions = totalExpansions;
    stats.totalTrades = totalTrades;
    stats.totalRaids = totalRaids;
    stats.totalAdaptations = totalAdaptations;
    for (std::size_t i = 0; i < agents.size(); ++i) {
        if (agents[i].population > 0) {
            ++stats.activeAgents;
            if (agents[i].population > stats.maxPopulation) {
                stats.maxPopulation = agents[i].population;
            }
        }
    }
    auto unlockedNow = achievements.Evaluate(stats);
    for (std::size_t i = 0; i < unlockedNow.size(); ++i) {
        if (overseer != nullptr) {
            overseer->EarnPoints(unlockedNow[i].rewardPoints);
        }
        if (m_activeProfile != nullptr) {
            const std::string& title = unlockedNow[i].title;
            if (std::find(m_activeProfile->unlockedAchievements.begin(),
                m_activeProfile->unlockedAchievements.end(),
                title) == m_activeProfile->unlockedAchievements.end()) {
                m_activeProfile->unlockedAchievements.push_back(title);
            }
        }
        LogEvent(
            EventCategory::Achievement,
            unlockedNow[i].title + " - " + unlockedNow[i].description +
            " (+" + std::to_string(unlockedNow[i].rewardPoints) + " OP)"
        );
    }
    if (!unlockedNow.empty()) {
        SaveCurrentProgress();
    }
}
int Sim::GetTotalFoodRegenMod() const {
    int total = 0;
    for (std::size_t i = 0; i < activeModifiers.size(); ++i) {
        total += activeModifiers[i].foodRegenDelta;
    }
    return total;
}
int Sim::GetTotalMaterialRegenMod() const {
    int total = 0;
    for (std::size_t i = 0; i < activeModifiers.size(); ++i) {
        total += activeModifiers[i].materialRegenDelta;
    }
    return total;
}
int Sim::GetTotalAggressionDriftMod() const {
    int total = 0;
    for (std::size_t i = 0; i < activeModifiers.size(); ++i) {
        total += activeModifiers[i].aggressionDriftDelta;
    }
    return total;
}
int Sim::GetTotalTradeBonusMod() const {
    int total = 0;
    for (std::size_t i = 0; i < activeModifiers.size(); ++i) {
        total += activeModifiers[i].tradeBonusDelta;
    }
    return total;
}
int Sim::GetTotalHarmonyMod() const {
    int total = 0;
    for (std::size_t i = 0; i < activeModifiers.size(); ++i) {
        total += activeModifiers[i].harmonyBonusDelta;
    }
    return total;
}
void Sim::LogEvent(EventCategory category, const std::string& text) {
    SimEvent entry;
    entry.tick = currentTick;
    entry.category = category;
    entry.message = text;
    eventLog.push_back(entry);
    if (eventLog.size() > 200) {
        eventLog.erase(eventLog.begin());
    }
}
void Sim::CompleteMilestone(const std::string& flagName, int rewardPoints, Overseer* overseer) {
    bool newlyCompleted = true;
    if (m_activeProfile != nullptr) {
        if (m_activeProfile->progressFlags[flagName]) {
            newlyCompleted = false;
        }
        else {
            m_activeProfile->progressFlags[flagName] = true;
            SaveCurrentProgress();
        }
    }
    if (newlyCompleted && overseer != nullptr && rewardPoints > 0) {
        overseer->EarnPoints(rewardPoints);
    }
}
void Sim::SaveCurrentProgress() const {
    if (m_profileMgr && m_activeProfile) {
        m_profileMgr->SaveProfile(*m_activeProfile);
    }
}







