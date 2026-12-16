#include "Sim.h"
#include "SimUtils.h"
#include "WorldData.h"
#include "AgentAI.h"
#include "DiplomacySystem.h"
#include "PersonalitySystem.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace {
    std::string BuildWorldSavePath(const Profile* profile) {
        if (!profile || profile->profileName.empty()) {
            return "";
        }
        std::filesystem::path saveDir("Saves");
        if (!std::filesystem::exists(saveDir)) {
            std::filesystem::create_directories(saveDir);
        }
        return (saveDir / (profile->profileName + ".wld")).string();
    }

    std::string SanitizePipe(const std::string& text) {
        std::string clean = text;
        for (std::size_t i = 0; i < clean.size(); ++i) {
            if (clean[i] == '|' || clean[i] == '\n' || clean[i] == '\r') {
                clean[i] = ' ';
            }
        }
        return clean;
    }
}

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
    newAgent.personality = PersonalitySystem::ResolveArchetype(newAgent);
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

    if (newAgent.personality == PersonalityArchetype::Chaotic) {
        newAgent.catastropheChance = 20;
    }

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
        SaveWorldState(BuildWorldSavePath(m_activeProfile));
    }
}
bool Sim::HasSavedWorld() const {
    std::string path = BuildWorldSavePath(m_activeProfile);
    return !path.empty() && std::filesystem::exists(path);
}
bool Sim::SaveWorldState(const std::string& filePath) const {
    if (filePath.empty()) {
        return false;
    }
    std::ofstream out(filePath);
    if (!out.is_open()) {
        return false;
    }
    out << "META|" << currentTick << "|" << totalExpansions << "|"
        << totalTrades << "|" << totalRaids << "|" << totalAdaptations << "\n";
    for (std::size_t i = 0; i < sectors.size(); ++i) {
        const Sector& s = sectors[i];
        out << "SECTOR|" << s.id << "|" << SanitizePipe(s.name) << "|"
            << static_cast<int>(s.biome) << "|" << s.foodSupply << "|"
            << s.materialSupply << "|" << s.ownerAgentId << "\n";
    }
    for (std::size_t i = 0; i < agents.size(); ++i) {
        const Agent& a = agents[i];
        out << "AGENT|" << a.id << "|" << SanitizePipe(a.name) << "|"
            << SanitizePipe(a.species) << "|" << static_cast<int>(a.preferredBiome) << "|"
            << static_cast<int>(a.personality) << "|" << a.population << "|"
            << a.food << "|" << a.materials << "|" << a.aggression << "|"
            << a.adaptability << "|" << a.boozeSupply << "|" << a.grudgeCount << "|"
            << a.catastropheChance << "|" << a.homeSectorId << "|" << a.targetSectorId << "|"
            << static_cast<int>(a.currentGoal) << "|" << a.foodBonus << "|"
            << a.materialBonus << "|" << a.tradeBonus << "|" << a.combatBonus << "|"
            << SanitizePipe(a.bonusSummary) << "|" << a.ticksSinceLastCrisis << "|"
            << a.lastAttackerId << "|";
        bool firstRel = true;
        for (const auto& kv : a.relations) {
            if (!firstRel) out << ",";
            out << kv.first << ":" << kv.second;
            firstRel = false;
        }
        out << "\n";
    }
    for (std::size_t i = 0; i < activeModifiers.size(); ++i) {
        const WorldModifier& m = activeModifiers[i];
        out << "MOD|" << SanitizePipe(m.id) << "|" << SanitizePipe(m.name) << "|"
            << SanitizePipe(m.description) << "|" << (m.isPermanent ? 1 : 0) << "|"
            << m.remainingTicks << "|" << m.foodRegenDelta << "|"
            << m.materialRegenDelta << "|" << m.aggressionDriftDelta << "|"
            << m.tradeBonusDelta << "|" << m.harmonyBonusDelta << "|" << m.costOP << "\n";
    }
    std::size_t startIdx = (eventLog.size() > 25) ? (eventLog.size() - 25) : 0;
    for (std::size_t i = startIdx; i < eventLog.size(); ++i) {
        const SimEvent& ev = eventLog[i];
        out << "EVENT|" << ev.tick << "|" << static_cast<int>(ev.category) << "|"
            << SanitizePipe(ev.message) << "\n";
    }
    return static_cast<bool>(out);
}
bool Sim::LoadWorldState(const std::string& filePath) {
    std::ifstream in(filePath);
    if (!in.is_open()) {
        return false;
    }
    sectors.clear();
    agents.clear();
    activeModifiers.clear();
    eventLog.clear();
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::vector<std::string> parts;
        std::stringstream ss(line);
        std::string token;
        while (std::getline(ss, token, '|')) {
            parts.push_back(token);
        }
        if (!line.empty() && line.back() == '|') {
            parts.push_back("");
        }
        if (parts.empty()) continue;
        if (parts[0] == "META" && parts.size() >= 6) {
            currentTick = std::stoi(parts[1]);
            totalExpansions = std::stoi(parts[2]);
            totalTrades = std::stoi(parts[3]);
            totalRaids = std::stoi(parts[4]);
            totalAdaptations = std::stoi(parts[5]);
        }
        else if (parts[0] == "SECTOR" && parts.size() >= 7) {
            Sector s;
            s.id = std::stoi(parts[1]);
            s.name = parts[2];
            s.biome = static_cast<BiomeType>(std::stoi(parts[3]));
            s.foodSupply = std::stoi(parts[4]);
            s.materialSupply = std::stoi(parts[5]);
            s.ownerAgentId = std::stoi(parts[6]);
            sectors.push_back(s);
        }
        else if (parts[0] == "AGENT" && parts.size() >= 25) {
            Agent a;
            a.id = std::stoi(parts[1]);
            a.name = parts[2];
            a.species = parts[3];
            a.preferredBiome = static_cast<BiomeType>(std::stoi(parts[4]));
            a.personality = static_cast<PersonalityArchetype>(std::stoi(parts[5]));
            a.population = std::stoi(parts[6]);
            a.food = std::stoi(parts[7]);
            a.materials = std::stoi(parts[8]);
            a.aggression = std::stoi(parts[9]);
            a.adaptability = std::stoi(parts[10]);
            a.boozeSupply = std::stoi(parts[11]);
            a.grudgeCount = std::stoi(parts[12]);
            a.catastropheChance = std::stoi(parts[13]);
            a.homeSectorId = std::stoi(parts[14]);
            a.targetSectorId = std::stoi(parts[15]);
            a.currentGoal = static_cast<AgentGoal>(std::stoi(parts[16]));
            a.foodBonus = std::stoi(parts[17]);
            a.materialBonus = std::stoi(parts[18]);
            a.tradeBonus = std::stoi(parts[19]);
            a.combatBonus = std::stoi(parts[20]);
            a.bonusSummary = parts[21];
            a.ticksSinceLastCrisis = std::stoi(parts[22]);
            a.lastAttackerId = std::stoi(parts[23]);
            if (!parts[24].empty()) {
                std::stringstream relStream(parts[24]);
                std::string relPair;
                while (std::getline(relStream, relPair, ',')) {
                    std::size_t colon = relPair.find(':');
                    if (colon != std::string::npos) {
                        int otherId = std::stoi(relPair.substr(0, colon));
                        int score = std::stoi(relPair.substr(colon + 1));
                        a.relations[otherId] = score;
                    }
                }
            }
            agents.push_back(a);
        }
        else if (parts[0] == "MOD" && parts.size() >= 12) {
            WorldModifier m;
            m.id = parts[1];
            m.name = parts[2];
            m.description = parts[3];
            m.isPermanent = (parts[4] == "1");
            m.remainingTicks = std::stoi(parts[5]);
            m.foodRegenDelta = std::stoi(parts[6]);
            m.materialRegenDelta = std::stoi(parts[7]);
            m.aggressionDriftDelta = std::stoi(parts[8]);
            m.tradeBonusDelta = std::stoi(parts[9]);
            m.harmonyBonusDelta = std::stoi(parts[10]);
            m.costOP = std::stoi(parts[11]);
            activeModifiers.push_back(m);
        }
        else if (parts[0] == "EVENT" && parts.size() >= 4) {
            SimEvent ev;
            ev.tick = std::stoi(parts[1]);
            ev.category = static_cast<EventCategory>(std::stoi(parts[2]));
            ev.message = parts[3];
            eventLog.push_back(ev);
        }
    }
    return !sectors.empty() || !agents.empty();
}







