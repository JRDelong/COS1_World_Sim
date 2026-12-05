
#include "Sim.h"
#include "LifeEventSystem.h"

#include <conio.h>
#include <chrono>
#include <thread>
#include <algorithm>
#include <iostream>
#include <string>
#include <cstdlib>

Sim::Sim()
    : currentTick(0),
    totalExpansions(0),
    totalTrades(0),
    totalRaids(0),
    totalAdaptations(0) {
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

    for (size_t i = 0; i < agents.size(); ++i) {
        Agent& agent = agents[i];

        if (agent.population <= 0) {
            continue;
        }

        ++agent.ticksSinceLastCrisis;

        if (aggressionDrift != 0) {
            agent.aggression = ClampValue(agent.aggression + aggressionDrift, 0, 100);
        }

        EvaluateAgentNeeds(agent);
        ExecuteAgentAction(agent);
        UpdatePopulationAndTraits(agent);

        if (agent.population <= 0) {
            continue;
        }

        if (agent.homeSectorId < 0 || agent.homeSectorId >= static_cast<int>(sectors.size())) {
            continue;
        }

        std::string strongestAlly;
        int bestAllyRel = 34;
        std::string worstRival;
        int worstRivalRel = -24;

        for (size_t other = 0; other < agents.size(); ++other) {
            if (other == i || agents[other].population <= 0) {
                continue;
            }
            int rel = GetRelation(agent, agents[other].id);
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
            GoalToString(agent.currentGoal),
            strongestAlly,
            worstRival
        );

        if (!event.occurred) {
            continue;
        }

        agent.population = ClampValue(agent.population + event.populationDelta, 0, 10000);
        agent.food = std::max(0, agent.food + event.foodDelta);
        agent.materials = std::max(0, agent.materials + event.materialsDelta);
        agent.aggression = ClampValue(agent.aggression + event.aggressionDelta, 0, 100);

        if (event.triggersCrisis) {
            agent.ticksSinceLastCrisis = 0;
        }

        LogEvent(EventCategory::Civilization, event.message);

        if (agent.population <= 0) {
            LogEvent(
                EventCategory::Civilization,
                agent.name + " (" + agent.species + ") has perished following a difficult period."
            );

            for (size_t s = 0; s < sectors.size(); ++s) {
                if (sectors[s].ownerAgentId == agent.id) {
                    sectors[s].ownerAgentId = -1;
                }
            }
        }
    }

    ProcessInterFactionReactions();
    ProcessAchievements(overseer);
}

void Sim::EvaluateMilestones(Overseer* overseer) {
    ProcessAchievements(overseer);
}

void Sim::AddSector(const std::string& name, BiomeType biome, int food, int materials) {
    Sector newSector;
    newSector.id = static_cast<int>(sectors.size());
    newSector.name = name;
    newSector.biome = biome;
    newSector.foodSupply = ClampValue(food, 0, 500);
    newSector.materialSupply = ClampValue(materials, 0, 500);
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
    if (sectors[startSectorId].ownerAgentId != -1) {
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
    newAgent.aggression = ClampValue(startingAggression, 0, 100);
    newAgent.adaptability = ClampValue(startingAdaptability, 0, 100);
    newAgent.homeSectorId = startSectorId;
    newAgent.foodBonus = foodBonus;
    newAgent.materialBonus = materialBonus;
    newAgent.tradeBonus = tradeBonus;
    newAgent.combatBonus = combatBonus;
    newAgent.bonusSummary = bonusSummary;
    newAgent.currentGoal = AgentGoal::Forage;
    newAgent.targetSectorId = startSectorId;

    sectors[startSectorId].ownerAgentId = newAgent.id;
    agents.push_back(newAgent);

    LogEvent(
        EventCategory::Civilization,
        newAgent.name + " (" + newAgent.species + ") arose in " + sectors[startSectorId].name + "."
    );
    ProcessAchievements(overseer);
}

void Sim::ApplyWorldModifier(const WorldModifier& modifier) {
    for (size_t i = 0; i < activeModifiers.size(); ++i) {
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
    for (size_t i = 0; i < activeModifiers.size(); ++i) {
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
    if (agents[agentId].population <= 0) {
        return false;
    }

    agents[agentId].hasGuidance = true;
    agents[agentId].suggestedGoal = goal;

    LogEvent(
        EventCategory::WorldLaw,
        "The Overseer whispered guidance to " + agents[agentId].name + " (" + GoalToString(goal) + ")."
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
        recent.push_back(eventLog[i]);
    }
    return recent;
}

std::string Sim::GoalToString(AgentGoal goal) {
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

std::string Sim::CategoryTag(EventCategory cat) {
    switch (cat) {
    case EventCategory::Civilization: return "[CIV] ";
    case EventCategory::Conflict:     return "[WAR] ";
    case EventCategory::Nature:       return "[NAT] ";
    case EventCategory::WorldLaw:     return "[LAW] ";
    case EventCategory::Achievement:  return "[ACH] ";
    }
    return "[LOG] ";
}

void Sim::UpdateModifiers() {
    for (size_t i = 0; i < activeModifiers.size(); ) {
        if (!activeModifiers[i].isPermanent) {
            --activeModifiers[i].remainingTicks;
            if (activeModifiers[i].remainingTicks <= 0) {
                LogEvent(EventCategory::WorldLaw, "World phenomenon faded: " + activeModifiers[i].name + ".");
                activeModifiers.erase(activeModifiers.begin() + i);
                continue;
            }
        }
        ++i;
    }
}

void Sim::UpdateResources() {
    int globalFoodMod = GetTotalFoodRegenMod();
    int globalMatMod = GetTotalMaterialRegenMod();

    for (size_t i = 0; i < sectors.size(); ++i) {
        int foodRegen = WorldCatalog::GetBaseFoodRegen(sectors[i].biome);
        int matRegen = WorldCatalog::GetBaseMaterialRegen(sectors[i].biome);

        int finalFoodRegen = std::max(0, foodRegen + globalFoodMod);
        int finalMatRegen = std::max(0, matRegen + globalMatMod);

        sectors[i].foodSupply = ClampValue(sectors[i].foodSupply + finalFoodRegen, 0, 500);
        sectors[i].materialSupply = ClampValue(sectors[i].materialSupply + finalMatRegen, 0, 500);
    }
}

int Sim::ComputeDeterministicRoll(int salt) const {
    unsigned int seed = static_cast<unsigned int>(
        (currentTick + 1) * 1103515245u + (salt + 7) * 12345u
        );
    return static_cast<int>((seed >> 16) % 100u);
}

bool Sim::TryApplyGuidance(Agent& agent) {
    if (!agent.hasGuidance) {
        return false;
    }

    AgentGoal whisper = agent.suggestedGoal;
    agent.hasGuidance = false;

    int consumption = std::max(1, agent.population / 3);
    int emergencyFood = consumption * 2;

    if (agent.food < emergencyFood && whisper != AgentGoal::Forage && whisper != AgentGoal::Farm) {
        LogEvent(
            EventCategory::Civilization,
            agent.name + " ignored the Overseer's guidance to " + GoalToString(whisper) + " due to hunger."
        );
        return false;
    }

    int complianceChance = 55;

    if (whisper == AgentGoal::Raid) {
        if (agent.aggression >= 55) {
            complianceChance += 25;
        }
        else if (agent.aggression < 35) {
            complianceChance -= 30;
        }
    }
    else if (whisper == AgentGoal::Trade || whisper == AgentGoal::Farm) {
        if (agent.aggression < 45) {
            complianceChance += 20;
        }
        else if (agent.aggression >= 70) {
            complianceChance -= 20;
        }
    }
    else if (whisper == AgentGoal::Expand) {
        if (agent.materials >= 20) {
            complianceChance += 15;
        }
        else {
            complianceChance -= 25;
        }
    }
    if (agent.population >= 60) {
        complianceChance -= 15;
    }
    complianceChance = ClampValue(complianceChance, 10, 90);
    int roll = ComputeDeterministicRoll(agent.id * 31 + agent.population);
    if (roll >= complianceChance) {
        LogEvent(
            EventCategory::Civilization,
            agent.name + " ignored the Overseer's guidance to " + GoalToString(whisper) + " and followed its own instincts."
        );
        return false;
    }
    agent.currentGoal = whisper;
    agent.targetSectorId = agent.homeSectorId;
    if (whisper == AgentGoal::Forage) {
        int bestFood = -1;
        for (size_t i = 0; i < sectors.size(); ++i) {
            if (sectors[i].ownerAgentId == agent.id && sectors[i].foodSupply > bestFood) {
                bestFood = sectors[i].foodSupply;
                agent.targetSectorId = sectors[i].id;
            }
        }
    }
    else if (whisper == AgentGoal::Farm) {
        int bestRegen = -1;
        for (size_t i = 0; i < sectors.size(); ++i) {
            if (sectors[i].ownerAgentId == agent.id) {
                int regen = WorldCatalog::GetBaseFoodRegen(sectors[i].biome);
                if (regen > bestRegen) {
                    bestRegen = regen;
                    agent.targetSectorId = sectors[i].id;
                }
            }
        }
    }
    else if (whisper == AgentGoal::Expand) {
        int bestScore = -1000;
        int bestSector = -1;
        for (size_t i = 0; i < sectors.size(); ++i) {
            if (sectors[i].ownerAgentId == -1) {
                int score = CalculateBiomeHarmony(agent, sectors[i]) + sectors[i].foodSupply;
                if (score > bestScore) {
                    bestScore = score;
                    bestSector = sectors[i].id;
                }
            }
        }
        if (bestSector == -1) {
            LogEvent(
                EventCategory::Civilization,
                agent.name + " wished to heed the Overseer, but found no unclaimed land to Expand into."
            );
            return false;
        }
        agent.targetSectorId = bestSector;
    }
    else if (whisper == AgentGoal::Trade) {
        int partnerSector = -1;
        for (size_t i = 0; i < agents.size(); ++i) {
            if (agents[i].id != agent.id && agents[i].population > 0) {
                partnerSector = agents[i].homeSectorId;
                break;
            }
        }
        if (partnerSector == -1) {
            LogEvent(
                EventCategory::Civilization,
                agent.name + " wished to Trade, but no other civilizations exist."
            );
            return false;
        }
        agent.targetSectorId = partnerSector;
    }
    else if (whisper == AgentGoal::Raid) {
        int rivalSector = -1;
        for (size_t i = 0; i < sectors.size(); ++i) {
            if (sectors[i].ownerAgentId != -1 && sectors[i].ownerAgentId != agent.id) {
                rivalSector = sectors[i].id;
                break;
            }
        }
        if (rivalSector == -1) {
            LogEvent(
                EventCategory::Civilization,
                agent.name + " looked for a rival to Raid, but found none."
            );
            return false;
        }
        agent.targetSectorId = rivalSector;
    }
    else if (whisper == AgentGoal::Fortify) {
        int bestMat = -1;
        for (size_t i = 0; i < sectors.size(); ++i) {
            if (sectors[i].ownerAgentId == agent.id && sectors[i].materialSupply > bestMat) {
                bestMat = sectors[i].materialSupply;
                agent.targetSectorId = sectors[i].id;
            }
        }
    }
    LogEvent(
        EventCategory::Civilization,
        agent.name + " heeded the Overseer's guidance to " + GoalToString(whisper) + "!"
    );
    return true;
}

void Sim::EvaluateAgentNeeds(Agent& agent) {
    if (sectors.empty()) {
        return;
    }

    if (TryApplyGuidance(agent)) {
        return;
    }

    int consumption = std::max(1, agent.population / 3);
    int emergencyFood = consumption * 2;
    int safeFoodBuffer = consumption + 15;
    agent.targetSectorId = agent.homeSectorId;

    if (agent.food < emergencyFood) {
        int bestFood = 14;
        int bestSector = -1;
        for (size_t i = 0; i < sectors.size(); ++i) {
            if (sectors[i].ownerAgentId == agent.id && sectors[i].foodSupply > bestFood) {
                bestFood = sectors[i].foodSupply;
                bestSector = sectors[i].id;
            }
        }
        if (bestSector != -1) {
            agent.currentGoal = AgentGoal::Forage;
            agent.targetSectorId = bestSector;
            return;
        }
    }

    if (agent.food < safeFoodBuffer) {
        agent.currentGoal = AgentGoal::Farm;
        int bestRegen = -1;
        for (size_t i = 0; i < sectors.size(); ++i) {
            if (sectors[i].ownerAgentId == agent.id) {
                int regen = WorldCatalog::GetBaseFoodRegen(sectors[i].biome);
                if (regen > bestRegen) {
                    bestRegen = regen;
                    agent.targetSectorId = sectors[i].id;
                }
            }
        }
        return;
    }

    if (agent.ticksSinceLastCrisis <= 2 && agent.materials < 30) {
        agent.currentGoal = AgentGoal::Fortify;
        int bestMat = -1;
        for (size_t i = 0; i < sectors.size(); ++i) {
            if (sectors[i].ownerAgentId == agent.id && sectors[i].materialSupply > bestMat) {
                bestMat = sectors[i].materialSupply;
                agent.targetSectorId = sectors[i].id;
            }
        }
        return;
    }

    int ownedSectors = 0;
    for (size_t i = 0; i < sectors.size(); ++i) {
        if (sectors[i].ownerAgentId == agent.id) {
            ++ownedSectors;
        }
    }
    int popCap = std::max(50, ownedSectors * 50);

    if (agent.materials >= 20 && (agent.population >= popCap - 5 || agent.materials >= 20)) {
        int bestScore = -1000;
        int bestSector = -1;

        for (size_t i = 0; i < sectors.size(); ++i) {
            if (sectors[i].ownerAgentId == -1) {
                int score = CalculateBiomeHarmony(agent, sectors[i]) + sectors[i].foodSupply;
                if (score > bestScore) {
                    bestScore = score;
                    bestSector = sectors[i].id;
                }
            }
        }

        if (bestSector != -1) {
            agent.currentGoal = AgentGoal::Expand;
            agent.targetSectorId = bestSector;
            return;
        }
    }

    int bestRaidSector = -1;
    int bestTargetPriority = -1000;

    for (size_t i = 0; i < sectors.size(); ++i) {
        int ownerId = sectors[i].ownerAgentId;
        if (ownerId == -1 || ownerId == agent.id || ownerId >= static_cast<int>(agents.size())) {
            continue;
        }

        const Agent& rival = agents[static_cast<std::size_t>(ownerId)];
        if (rival.population <= 0) {
            continue;
        }

        int rel = GetRelation(agent, rival.id);

        if (rel >= 35) {
            continue;
        }

        bool isVengeanceTarget = (agent.lastAttackerId == rival.id && rel <= -25);
        bool isWeakTarget = (rival.food == 0 || rival.population <= 14);
        bool wantsToRaid =
            (isVengeanceTarget && agent.aggression >= 40 && agent.population >= 18) ||
            (isWeakTarget && agent.aggression >= 50 && agent.population >= 18) ||
            (agent.aggression >= 60 && agent.population >= 22);

        if (wantsToRaid) {
            int priority = -rel;
            if (isVengeanceTarget) priority += 50;
            if (isWeakTarget) priority += 30;
            if (sectors[i].id != rival.homeSectorId) priority += 15;

            if (priority > bestTargetPriority) {
                bestTargetPriority = priority;
                bestRaidSector = sectors[i].id;
            }
        }
    }

    if (bestRaidSector != -1) {
        agent.currentGoal = AgentGoal::Raid;
        agent.targetSectorId = bestRaidSector;
        return;
    }

    if (agent.materials < 25 && agent.food >= 15) {
        int bestTradeSector = -1;
        int bestTradeRel = -1000;

        for (size_t i = 0; i < agents.size(); ++i) {
            if (agents[i].id == agent.id || agents[i].population <= 0 || agents[i].materials < 10) {
                continue;
            }
            int rel = GetRelation(agent, agents[i].id);
            if (rel >= -20 && agents[i].aggression < 70 && rel > bestTradeRel) {
                bestTradeRel = rel;
                bestTradeSector = agents[i].homeSectorId;
            }
        }

        if (bestTradeSector != -1) {
            agent.currentGoal = AgentGoal::Trade;
            agent.targetSectorId = bestTradeSector;
            return;
        }
    }

    agent.currentGoal = AgentGoal::Fortify;
    agent.targetSectorId = agent.homeSectorId;
    int bestMat = -1;
    for (size_t i = 0; i < sectors.size(); ++i) {
        if (sectors[i].ownerAgentId == agent.id && sectors[i].materialSupply > bestMat) {
            bestMat = sectors[i].materialSupply;
            agent.targetSectorId = sectors[i].id;
        }
    }
}

void Sim::ExecuteAgentAction(Agent& agent) {
    if (agent.targetSectorId < 0 ||
        agent.targetSectorId >= static_cast<int>(sectors.size())) {
        return;
    }

    Sector& target = sectors[agent.targetSectorId];
    int harmony = CalculateBiomeHarmony(agent, target);

    switch (agent.currentGoal) {

    case AgentGoal::Forage: {
        int baseGather =
            12 + (agent.population / 3) + (harmony / 10) + agent.foodBonus;

        if (baseGather < 8) {
            baseGather = 8;
        }

        int gathered = std::min(target.foodSupply, baseGather);

        target.foodSupply -= gathered;
        agent.food += gathered;
        break;
    }

    case AgentGoal::Farm: {
        int consumption = std::max(1, agent.population / 3);

        int biomeFertility =
            WorldCatalog::GetBaseFoodRegen(target.biome) * 2;

        int harvestedCrops =
            consumption + 6 + (biomeFertility / 2) +
            (harmony / 10) + agent.foodBonus;

        if (harvestedCrops < consumption + 5) {
            harvestedCrops = consumption + 5;
        }

        agent.food += harvestedCrops;
        break;
    }

    case AgentGoal::Expand: {
        if (target.ownerAgentId == -1 &&
            agent.materials >= 20) {

            agent.materials -= 20;
            target.ownerAgentId = agent.id;

            ++totalExpansions;

            LogEvent(
                EventCategory::Civilization,
                "The " + agent.name +
                " settlement spread into " + target.name +
                ", claiming new ground for its people."
            );
        }
        break;
    }

    case AgentGoal::Trade: {
        int partnerId = target.ownerAgentId;

        if (partnerId >= 0 &&
            partnerId < static_cast<int>(agents.size()) &&
            partnerId != agent.id) {

            Agent& partner = agents[partnerId];

            if (agent.food >= 15 &&
                partner.materials >= 10) {

                int bonus =
                    std::max(0, GetTotalTradeBonusMod()) + agent.tradeBonus;

                agent.food -= 15;
                partner.food += 15 + bonus;

                partner.materials -= 10;
                agent.materials += 10 + bonus;

                ++totalTrades;

                LogEvent(
                    EventCategory::Civilization,
                    "Travelers from the " + agent.name +
                    " met with members of the " + partner.name +
                    " and exchanged supplies."
                );
            }
        }
        break;
    }

    case AgentGoal::Fortify: {
        int gatheredMat = std::min(
            target.materialSupply,
            6 + (agent.population / 8) + agent.materialBonus
        );

        target.materialSupply -= gatheredMat;
        agent.materials += gatheredMat;
        break;
    }

    case AgentGoal::Raid: {
        int defenderId = target.ownerAgentId;

        if (defenderId >= 0 &&
            defenderId < static_cast<int>(agents.size()) &&
            defenderId != agent.id) {

            Agent& defender = agents[defenderId];
            if (defender.population <= 0 || agent.population <= 0) {
                break;
            }

            ++totalRaids;
            defender.lastAttackerId = agent.id;
            defender.ticksSinceLastCrisis = 0;
            ModifyRelation(agent, defender, -25);

            int roll = ComputeDeterministicRoll(agent.id * 17 + defender.id * 31);

            int attackPower =
                (agent.population / 4) + (agent.aggression / 15) + agent.combatBonus + (roll % 4);

            int defensePower =
                (defender.population / 4) + (defender.materials / 6) + defender.combatBonus + ((100 - roll) % 4);

            int defenderDeaths = std::max(1, attackPower - (defensePower / 3));
            int attackerDeaths = std::max(1, (defensePower / 2) - (attackPower / 4));

            defenderDeaths = std::min(defenderDeaths, std::max(1, defender.population / 2));
            attackerDeaths = std::min(attackerDeaths, std::max(1, agent.population / 3));

            if (attackPower > defensePower) {
                defender.population = ClampValue(defender.population - defenderDeaths, 0, 10000);
                agent.population = ClampValue(agent.population - attackerDeaths, 0, 10000);

                int stolenFood = std::min(defender.food, std::max(5, agent.population / 3));
                int stolenMat = std::min(defender.materials, 5);

                defender.food -= stolenFood;
                agent.food += stolenFood;
                defender.materials -= stolenMat;
                agent.materials += stolenMat;

                LogEvent(
                    EventCategory::Conflict,
                    "Raid bloodshed in " + target.name + "! " + agent.name + " lost " +
                    std::to_string(attackerDeaths) + " warriors while " + defender.name +
                    " suffered " + std::to_string(defenderDeaths) + " casualties and lost " +
                    std::to_string(stolenFood) + " food."
                );

                if (defender.population == 0 || target.id != defender.homeSectorId) {
                    target.ownerAgentId = agent.id;

                    LogEvent(
                        EventCategory::Conflict,
                        "The " + agent.name + " drove the " + defender.name +
                        " from " + target.name + " and seized control of the region."
                    );
                }
            }
            else {

                int failedAttackerDeaths = std::min(
                    std::max(2, attackerDeaths + 2),
                    std::max(1, agent.population / 2)
                );
                int repelledDefenderDeaths = std::min(
                    std::max(1, defenderDeaths / 2),
                    std::max(1, defender.population / 4)
                );

                agent.population = ClampValue(agent.population - failedAttackerDeaths, 0, 10000);
                defender.population = ClampValue(defender.population - repelledDefenderDeaths, 0, 10000);
                agent.aggression = ClampValue(agent.aggression - 10, 0, 100);

                LogEvent(
                    EventCategory::Conflict,
                    "The " + defender.name + " repelled a raid on " + target.name +
                    " by the " + agent.name + " (" + std::to_string(failedAttackerDeaths) +
                    " attackers slain, " + std::to_string(repelledDefenderDeaths) + " defenders lost)."
                );
            }

            if (defender.population <= 0) {
                defender.population = 0;
                for (size_t s = 0; s < sectors.size(); ++s) {
                    if (sectors[s].ownerAgentId == defender.id) {
                        sectors[s].ownerAgentId = -1;
                    }
                }
                LogEvent(
                    EventCategory::Civilization,
                    "EXTINCTION: The " + defender.name + " (" + defender.species + ") were wiped out in war."
                );
            }

            if (agent.population <= 0) {
                agent.population = 0;
                for (size_t s = 0; s < sectors.size(); ++s) {
                    if (sectors[s].ownerAgentId == agent.id) {
                        sectors[s].ownerAgentId = -1;
                    }
                }
                LogEvent(
                    EventCategory::Civilization,
                    "EXTINCTION: The " + agent.name + " (" + agent.species + ") perished during their assault."
                );
            }
        }
        break;
    }
    }
}

void Sim::UpdatePopulationAndTraits(Agent& agent) {
    if (agent.population <= 0) {
        return;
    }

    int consumption = std::max(1, agent.population / 3);

    int ownedSectors = 0;
    for (size_t i = 0; i < sectors.size(); ++i) {
        if (sectors[i].ownerAgentId == agent.id) {
            ++ownedSectors;
        }
    }
    int popCap = std::max(50, (ownedSectors * 50) + (agent.materials / 2));
    if (popCap > 10000) {
        popCap = 10000;
    }

    if (agent.food >= consumption) {
        agent.food -= consumption;

        int surplusThreshold = consumption * 3;
        if (agent.food >= surplusThreshold && agent.population < popCap) {
            int growth = std::max(1, agent.population / 12);

            if (agent.food >= consumption * 6) {
                growth += 1;
            }

            if (agent.homeSectorId >= 0 && agent.homeSectorId < static_cast<int>(sectors.size())) {
                int harmony = CalculateBiomeHarmony(agent, sectors[agent.homeSectorId]);
                if (harmony >= 15) {
                    growth += 1;
                }
            }

            int actualGrowth = std::min(growth, popCap - agent.population);
            if (actualGrowth > 0) {
                agent.population += actualGrowth;
                agent.food = std::max(0, agent.food - actualGrowth);

                LogEvent(
                    EventCategory::Civilization,
                    agent.name + " thrived and grew by +" + std::to_string(actualGrowth) +
                    " population (Total: " + std::to_string(agent.population) +
                    "/" + std::to_string(popCap) + ")."
                );
            }
        }

        if (agent.population >= 26 || agent.materials >= 35) {
            agent.aggression = ClampValue(agent.aggression + 2, 0, 100);
        }
    }
    else {
        int deficit = consumption - agent.food;
        agent.food = 0;

        int starvationDeaths = std::max(1, (deficit + 1) / 2);
        if (deficit >= consumption) {
            starvationDeaths += agent.population / 10;
        }

        agent.population = ClampValue(agent.population - starvationDeaths, 0, 10000);
        agent.aggression = ClampValue(agent.aggression + 5, 0, 100);
        agent.ticksSinceLastCrisis = 0;

        LogEvent(
            EventCategory::Civilization,
            agent.name + " lost " + std::to_string(starvationDeaths) +
            " lives to starvation (Pop: " + std::to_string(agent.population) + ")."
        );

        if (agent.population == 0) {
            LogEvent(
                EventCategory::Civilization,
                "EXTINCTION: " + agent.name + " (" + agent.species + ") perished from famine."
            );
            for (size_t i = 0; i < sectors.size(); ++i) {
                if (sectors[i].ownerAgentId == agent.id) {
                    sectors[i].ownerAgentId = -1;
                }
            }
            return;
        }
    }

    if (agent.homeSectorId >= 0 && agent.homeSectorId < static_cast<int>(sectors.size())) {
        BiomeType homeBiome = sectors[agent.homeSectorId].biome;
        if (homeBiome != agent.preferredBiome) {
            agent.adaptability = ClampValue(agent.adaptability + 1, 0, 100);
            if (agent.adaptability >= 100) {
                agent.preferredBiome = homeBiome;
                ++totalAdaptations;
                LogEvent(
                    EventCategory::Nature,
                    agent.name + " adapted to thrive in " + sectors[agent.homeSectorId].name + "."
                );
            }
        }
    }
}

void Sim::ProcessAchievements(Overseer* overseer) {
    WorldMilestoneStats stats;
    stats.totalSectors = static_cast<int>(sectors.size());
    stats.totalExpansions = totalExpansions;
    stats.totalTrades = totalTrades;
    stats.totalRaids = totalRaids;
    stats.totalAdaptations = totalAdaptations;
    for (size_t i = 0; i < agents.size(); ++i) {
        if (agents[i].population > 0) {
            ++stats.activeAgents;
            if (agents[i].population > stats.maxPopulation) {
                stats.maxPopulation = agents[i].population;
            }
        }
    }
    auto unlockedNow = achievements.Evaluate(stats);
    for (size_t i = 0; i < unlockedNow.size(); ++i) {
        if (overseer != nullptr) {
            overseer->EarnPoints(unlockedNow[i].rewardPoints);
        }
        LogEvent(
            EventCategory::Achievement,
            unlockedNow[i].title + " - " + unlockedNow[i].description +
            " (+" + std::to_string(unlockedNow[i].rewardPoints) + " OP)"
        );
    }
}

int Sim::GetTotalFoodRegenMod() const {
    int total = 0;
    for (size_t i = 0; i < activeModifiers.size(); ++i) {
        total += activeModifiers[i].foodRegenDelta;
    }
    return total;
}

int Sim::GetTotalMaterialRegenMod() const {
    int total = 0;
    for (size_t i = 0; i < activeModifiers.size(); ++i) {
        total += activeModifiers[i].materialRegenDelta;
    }
    return total;
}

int Sim::GetTotalAggressionDriftMod() const {
    int total = 0;
    for (size_t i = 0; i < activeModifiers.size(); ++i) {
        total += activeModifiers[i].aggressionDriftDelta;
    }
    return total;
}

int Sim::GetTotalTradeBonusMod() const {
    int total = 0;
    for (size_t i = 0; i < activeModifiers.size(); ++i) {
        total += activeModifiers[i].tradeBonusDelta;
    }
    return total;
}

int Sim::GetTotalHarmonyMod() const {
    int total = 0;
    for (size_t i = 0; i < activeModifiers.size(); ++i) {
        total += activeModifiers[i].harmonyBonusDelta;
    }
    return total;
}

int Sim::CalculateBiomeHarmony(const Agent& agent, const Sector& sector) const {
    int baseHarmony = (agent.preferredBiome == sector.biome)
        ? 30
        : (-20 + (agent.adaptability / 5));
    return baseHarmony + GetTotalHarmonyMod();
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

int Sim::ClampValue(int value, int minVal, int maxVal) const {
    if (value < minVal) {
        return minVal;
    }
    if (value > maxVal) {
        return maxVal;
    }
    return value;
}

int Sim::GetRelation(const Agent& a, int otherId) const {
    auto it = a.relations.find(otherId);
    return (it != a.relations.end()) ? it->second : 0;
}

void Sim::ModifyRelation(Agent& a, Agent& b, int delta) {
    a.relations[b.id] = ClampValue(GetRelation(a, b.id) + delta, -100, 100);
    b.relations[a.id] = ClampValue(GetRelation(b, a.id) + delta, -100, 100);
}

void Sim::ProcessInterFactionReactions() {
    for (size_t i = 0; i < agents.size(); ++i) {
        Agent& actor = agents[i];
        if (actor.population <= 0) {
            continue;
        }

        if (actor.food == 0) {
            for (size_t j = 0; j < agents.size(); ++j) {
                if (i == j || agents[j].population <= 0) {
                    continue;
                }
                Agent& neighbor = agents[j];
                int rel = GetRelation(actor, neighbor.id);

                if (rel >= 35 && neighbor.food >= 60) {
                    neighbor.food -= 15;
                    actor.food += 15;
                    ModifyRelation(actor, neighbor, 15);
                    LogEvent(
                        EventCategory::Civilization,
                        "Seeing the " + actor.name + " starving, the " + neighbor.name +
                        " dispatched an emergency caravan of food!"
                    );
                    break;
                }

                if (rel >= -10 && neighbor.food >= 50 && actor.population > 8) {
                    actor.population -= 2;
                    neighbor.population += 2;
                    neighbor.adaptability = ClampValue(neighbor.adaptability + 1, 0, 100);
                    LogEvent(
                        EventCategory::Civilization,
                        "Famine drove families from the " + actor.name +
                        " to seek refuge among the " + neighbor.name + "."
                    );
                    break;
                }
            }
        }

        if (currentTick % 6 == 0 && actor.food >= 50) {
            for (size_t j = i + 1; j < agents.size(); ++j) {
                if (agents[j].population > 0 && agents[j].food >= 50 &&
                    GetRelation(actor, agents[j].id) >= 60) {
                    actor.aggression = ClampValue(actor.aggression - 4, 0, 100);
                    agents[j].aggression = ClampValue(agents[j].aggression - 4, 0, 100);
                    LogEvent(
                        EventCategory::Civilization,
                        "The " + actor.name + " and " + agents[j].name +
                        " celebrated a grand festival of friendship, easing tensions across the realm."
                    );
                    break;
                }
            }
        }
    }
}






