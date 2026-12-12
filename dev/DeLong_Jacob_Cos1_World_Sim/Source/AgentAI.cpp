#include <algorithm>
#include <string>
#include "AgentAI.h"
#include "CombatSystem.h"
#include "DiplomacySystem.h"
#include "PersonalitySystem.h"
#include "Sim.h"
#include "SimUtils.h"

namespace AgentAI {

    bool TryApplyGuidance(Sim& sim, Agent& agent) {
        if (!agent.hasGuidance) {
            return false;
        }

        AgentGoal whisper = agent.suggestedGoal;
        agent.hasGuidance = false;

        int consumption = std::max(1, agent.population / 3);
        int emergencyFood = consumption * 2;

        if (agent.food < emergencyFood && whisper != AgentGoal::Forage && whisper != AgentGoal::Farm) {
            sim.LogEvent(
                EventCategory::Civilization,
                agent.name + " ignored the Overseer's guidance to " + SimUtils::GoalToString(whisper) + " due to hunger."
            );
            return false;
        }

        int complianceChance = 55 + PersonalitySystem::GetGuidanceComplianceMod(agent, whisper);

        if (whisper == AgentGoal::Raid) {
            if (agent.aggression >= 55) complianceChance += 25;
            else if (agent.aggression < 35) complianceChance -= 30;
        }
        else if (whisper == AgentGoal::Trade || whisper == AgentGoal::Farm) {
            if (agent.aggression < 45) complianceChance += 20;
            else if (agent.aggression >= 70) complianceChance -= 20;
        }
        else if (whisper == AgentGoal::Expand) {
            int expandCost = PersonalitySystem::GetExpandMaterialCost(agent);
            if (agent.materials >= expandCost) complianceChance += 15;
            else complianceChance -= 25;
        }

        if (agent.population >= 60) {
            complianceChance -= 15;
        }

        complianceChance = SimUtils::ClampValue(complianceChance, 10, 90);
        int roll = SimUtils::ComputeDeterministicRoll(sim.currentTick, agent.id * 31 + agent.population);

        if (roll >= complianceChance) {
            sim.LogEvent(
                EventCategory::Civilization,
                PersonalitySystem::GetGuidanceRefusalLog(agent, whisper)
            );
            return false;
        }

        agent.currentGoal = whisper;
        agent.targetSectorId = agent.homeSectorId;

        if (whisper == AgentGoal::Forage) {
            int bestFood = -1;
            for (size_t i = 0; i < sim.sectors.size(); ++i) {
                if (sim.sectors[i].ownerAgentId == agent.id && sim.sectors[i].foodSupply > bestFood) {
                    bestFood = sim.sectors[i].foodSupply;
                    agent.targetSectorId = sim.sectors[i].id;
                }
            }
        }
        else if (whisper == AgentGoal::Farm) {
            int bestRegen = -1;
            for (size_t i = 0; i < sim.sectors.size(); ++i) {
                if (sim.sectors[i].ownerAgentId == agent.id) {
                    int regen = WorldCatalog::GetBaseFoodRegen(sim.sectors[i].biome);
                    if (regen > bestRegen) {
                        bestRegen = regen;
                        agent.targetSectorId = sim.sectors[i].id;
                    }
                }
            }
        }
        else if (whisper == AgentGoal::Expand) {
            int bestScore = -1000;
            int bestSector = -1;
            int harmonyMod = sim.GetTotalHarmonyMod();
            for (size_t i = 0; i < sim.sectors.size(); ++i) {
                if (sim.sectors[i].ownerAgentId == -1) {
                    int score = SimUtils::CalculateBiomeHarmony(agent, sim.sectors[i], harmonyMod) + sim.sectors[i].foodSupply;
                    if (score > bestScore) {
                        bestScore = score;
                        bestSector = sim.sectors[i].id;
                    }
                }
            }
            if (bestSector == -1) {
                sim.LogEvent(
                    EventCategory::Civilization,
                    agent.name + " wished to heed the Overseer, but found no unclaimed land to Expand into."
                );
                return false;
            }
            agent.targetSectorId = bestSector;
        }
        else if (whisper == AgentGoal::Trade) {
            int partnerSector = -1;
            for (size_t i = 0; i < sim.agents.size(); ++i) {
                if (sim.agents[i].id != agent.id && sim.agents[i].population > 0) {
                    partnerSector = sim.agents[i].homeSectorId;
                    break;
                }
            }
            if (partnerSector == -1) {
                sim.LogEvent(
                    EventCategory::Civilization,
                    agent.name + " wished to Trade, but no other civilizations exist."
                );
                return false;
            }
            agent.targetSectorId = partnerSector;
        }
        else if (whisper == AgentGoal::Raid) {
            int rivalSector = -1;
            for (size_t i = 0; i < sim.sectors.size(); ++i) {
                if (sim.sectors[i].ownerAgentId != -1 && sim.sectors[i].ownerAgentId != agent.id) {
                    rivalSector = sim.sectors[i].id;
                    break;
                }
            }
            if (rivalSector == -1) {
                sim.LogEvent(
                    EventCategory::Civilization,
                    agent.name + " looked for a rival to Raid, but found none."
                );
                return false;
            }
            agent.targetSectorId = rivalSector;
        }
        else if (whisper == AgentGoal::Fortify) {
            int bestMat = -1;
            for (size_t i = 0; i < sim.sectors.size(); ++i) {
                if (sim.sectors[i].ownerAgentId == agent.id && sim.sectors[i].materialSupply > bestMat) {
                    bestMat = sim.sectors[i].materialSupply;
                    agent.targetSectorId = sim.sectors[i].id;
                }
            }
        }

        sim.LogEvent(
            EventCategory::Civilization,
            agent.name + " heeded the Overseer's guidance to " + SimUtils::GoalToString(whisper) + "!"
        );
        return true;
    }

    void EvaluateNeeds(Sim& sim, Agent& agent) {
        if (sim.sectors.empty() || TryApplyGuidance(sim, agent)) {
            return;
        }

        int consumption = std::max(1, agent.population / 3);
        int emergencyFood = consumption * 2;
        int safeFoodBuffer = consumption + 15;
        agent.targetSectorId = agent.homeSectorId;

        if (agent.food < emergencyFood) {
            int bestFood = 14;
            int bestSector = -1;
            for (size_t i = 0; i < sim.sectors.size(); ++i) {
                if (sim.sectors[i].ownerAgentId == agent.id && sim.sectors[i].foodSupply > bestFood) {
                    bestFood = sim.sectors[i].foodSupply;
                    bestSector = sim.sectors[i].id;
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
            for (size_t i = 0; i < sim.sectors.size(); ++i) {
                if (sim.sectors[i].ownerAgentId == agent.id) {
                    int regen = WorldCatalog::GetBaseFoodRegen(sim.sectors[i].biome);
                    if (regen > bestRegen) {
                        bestRegen = regen;
                        agent.targetSectorId = sim.sectors[i].id;
                    }
                }
            }
            return;
        }

        if (PersonalitySystem::ShouldTriggerSobrietyRaid(agent)) {
            for (size_t i = 0; i < sim.sectors.size(); ++i) {
                int ownerId = sim.sectors[i].ownerAgentId;
                if (ownerId != -1 && ownerId != agent.id && ownerId < static_cast<int>(sim.agents.size())) {
                    if (sim.agents[static_cast<std::size_t>(ownerId)].population > 0) {
                        agent.currentGoal = AgentGoal::Raid;
                        agent.targetSectorId = sim.sectors[i].id;
                        return;
                    }
                }
            }
        }

        if (agent.ticksSinceLastCrisis <= 2 && agent.materials < 30) {
            agent.currentGoal = AgentGoal::Fortify;
            int bestMat = -1;
            for (size_t i = 0; i < sim.sectors.size(); ++i) {
                if (sim.sectors[i].ownerAgentId == agent.id && sim.sectors[i].materialSupply > bestMat) {
                    bestMat = sim.sectors[i].materialSupply;
                    agent.targetSectorId = sim.sectors[i].id;
                }
            }
            return;
        }

        int ownedSectors = 0;
        for (size_t i = 0; i < sim.sectors.size(); ++i) {
            if (sim.sectors[i].ownerAgentId == agent.id) {
                ++ownedSectors;
            }
        }
        int popCap = std::max(50, ownedSectors * 50);

        int expandMatCost = PersonalitySystem::GetExpandMaterialCost(agent);
        int expandComfortMat = PersonalitySystem::GetExpandComfortMaterials(agent);

        if (agent.materials >= expandMatCost && (agent.population >= popCap - 5 || agent.materials >= expandComfortMat)) {
            int bestScore = -1000;
            int bestSector = -1;
            int harmonyMod = sim.GetTotalHarmonyMod();

            for (size_t i = 0; i < sim.sectors.size(); ++i) {
                if (sim.sectors[i].ownerAgentId == -1) {
                    int score = SimUtils::CalculateBiomeHarmony(agent, sim.sectors[i], harmonyMod) + sim.sectors[i].foodSupply;
                    if (score > bestScore) {
                        bestScore = score;
                        bestSector = sim.sectors[i].id;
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
        int raidAggressionFloor = PersonalitySystem::GetRaidAggressionFloor(agent);
        for (size_t i = 0; i < sim.sectors.size(); ++i) {
            int ownerId = sim.sectors[i].ownerAgentId;
            if (ownerId == -1 || ownerId == agent.id || ownerId >= static_cast<int>(sim.agents.size())) {
                continue;
            }
            const Agent& rival = sim.agents[static_cast<std::size_t>(ownerId)];
            if (rival.population <= 0) {
                continue;
            }
            int rel = DiplomacySystem::GetRelation(agent, rival.id);
            if (rel >= 35) {
                continue;
            }
            bool isVengeanceTarget = (agent.lastAttackerId == rival.id && rel <= -25);
            bool isWeakTarget = (rival.food == 0 || rival.population <= 14);
            bool hasGrudge = (agent.grudgeCount > 0 && rel < 0);
            bool wantsToRaid =
                (isVengeanceTarget && agent.aggression >= 40 && agent.population >= 18) ||
                (hasGrudge && agent.aggression >= 45 && agent.population >= 16) ||
                (isWeakTarget && agent.aggression >= 50 && agent.population >= 18) ||
                (agent.aggression >= raidAggressionFloor && agent.population >= 22);
            if (wantsToRaid) {
                int priority = -rel;
                if (isVengeanceTarget) priority += 50;
                if (hasGrudge) priority += 40;
                if (isWeakTarget) priority += 30;
                if (sim.sectors[i].id != rival.homeSectorId) priority += 15;
                if (priority > bestTargetPriority) {
                    bestTargetPriority = priority;
                    bestRaidSector = sim.sectors[i].id;
                }
            }
        }
        if (bestRaidSector != -1) {
            agent.currentGoal = AgentGoal::Raid;
            agent.targetSectorId = bestRaidSector;
            return;
        }
        int minTradeRel = PersonalitySystem::GetMinTradeRelation(agent);
        if (agent.materials < 25 && agent.food >= 15) {
            int bestTradeSector = -1;
            int bestTradeRel = -1000;
            for (size_t i = 0; i < sim.agents.size(); ++i) {
                if (sim.agents[i].id == agent.id || sim.agents[i].population <= 0 || sim.agents[i].materials < 10) {
                    continue;
                }
                int rel = DiplomacySystem::GetRelation(agent, sim.agents[i].id);
                if (rel >= minTradeRel && sim.agents[i].aggression < 70 && rel > bestTradeRel) {
                    bestTradeRel = rel;
                    bestTradeSector = sim.agents[i].homeSectorId;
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
        for (size_t i = 0; i < sim.sectors.size(); ++i) {
            if (sim.sectors[i].ownerAgentId == agent.id && sim.sectors[i].materialSupply > bestMat) {
                bestMat = sim.sectors[i].materialSupply;
                agent.targetSectorId = sim.sectors[i].id;
            }
        }
    }
    void ExecuteAction(Sim& sim, Agent& agent) {
        if (agent.targetSectorId < 0 ||
            agent.targetSectorId >= static_cast<int>(sim.sectors.size())) {
            return;
        }
        Sector& target = sim.sectors[agent.targetSectorId];
        int harmony = SimUtils::CalculateBiomeHarmony(agent, target, sim.GetTotalHarmonyMod());
        switch (agent.currentGoal) {
        case AgentGoal::Forage: {
            int baseGather = std::max(8, 12 + (agent.population / 3) + (harmony / 10) + agent.foodBonus);
            int gathered = std::min(target.foodSupply, baseGather);
            target.foodSupply -= gathered;
            agent.food += gathered;
            break;
        }
        case AgentGoal::Farm: {
            int consumption = std::max(1, agent.population / 3);
            int biomeFertility = WorldCatalog::GetBaseFoodRegen(target.biome) * 2;
            int harvestedCrops = std::max(
                consumption + 5,
                consumption + 6 + (biomeFertility / 2) + (harmony / 10) + agent.foodBonus
            );
            agent.food += harvestedCrops;
            break;
        }
        case AgentGoal::Expand: {
            int matCost = PersonalitySystem::GetExpandMaterialCost(agent);
            if (target.ownerAgentId == -1 && agent.materials >= matCost) {
                agent.materials -= matCost;
                target.ownerAgentId = agent.id;
                ++sim.totalExpansions;
                PersonalitySystem::OnExpand(sim, agent, target);
            }
            break;
        }
        case AgentGoal::Trade: {
            int partnerId = target.ownerAgentId;
            if (partnerId >= 0 &&
                partnerId < static_cast<int>(sim.agents.size()) &&
                partnerId != agent.id) {
                Agent& partner = sim.agents[partnerId];
                if (agent.food >= 15 && partner.materials >= 10) {
                    int bonus = std::max(0, sim.GetTotalTradeBonusMod()) + agent.tradeBonus;
                    PersonalitySystem::OnTrade(sim, agent, partner, bonus);
                }
            }
            break;
        }
        case AgentGoal::Fortify: {
            int personalityBonus = PersonalitySystem::GetFortifyMaterialBonus(agent);
            int gatheredMat = std::min(
                target.materialSupply,
                6 + (agent.population / 8) + agent.materialBonus + personalityBonus
            );
            target.materialSupply -= gatheredMat;
            agent.materials += gatheredMat;
            PersonalitySystem::OnFortify(sim, agent);
            break;
        }
        case AgentGoal::Raid:
            PersonalitySystem::OnPreRaid(agent);
            CombatSystem::ResolveRaid(sim, agent, target);
            break;
        }
    }
    void UpdatePopulationAndTraits(Sim& sim, Agent& agent) {
        if (agent.population <= 0) {
            return;
        }
        PersonalitySystem::ProcessTickUpkeep(sim, agent);
        int consumption = std::max(1, agent.population / 3);
        int ownedSectors = 0;
        for (size_t i = 0; i < sim.sectors.size(); ++i) {
            if (sim.sectors[i].ownerAgentId == agent.id) {
                ++ownedSectors;
            }
        }
        int popCap = std::min(10000, std::max(50, (ownedSectors * 50) + (agent.materials / 2)));
        if (agent.food >= consumption) {
            agent.food -= consumption;
            int surplusThreshold = consumption * 3;
            if (agent.food >= surplusThreshold && agent.population < popCap) {
                int growth = std::max(1, agent.population / 12);
                if (agent.food >= consumption * 6) {
                    growth += 1;
                }
                if (agent.homeSectorId >= 0 && agent.homeSectorId < static_cast<int>(sim.sectors.size())) {
                    int harmony = SimUtils::CalculateBiomeHarmony(
                        agent,
                        sim.sectors[agent.homeSectorId],
                        sim.GetTotalHarmonyMod()
                    );
                    if (harmony >= 15) {
                        growth += 1;
                    }
                }
                int actualGrowth = std::min(growth, popCap - agent.population);
                if (actualGrowth > 0) {
                    agent.population += actualGrowth;
                    agent.food = std::max(0, agent.food - actualGrowth);
                    sim.LogEvent(
                        EventCategory::Civilization,
                        agent.name + " thrived and grew by +" + std::to_string(actualGrowth) +
                        " population (Total: " + std::to_string(agent.population) +
                        "/" + std::to_string(popCap) + ")."
                    );
                }
            }
            if (agent.population >= 26 || agent.materials >= 35) {
                agent.aggression = SimUtils::ClampValue(agent.aggression + 2, 0, 100);
            }
        }
        else {
            int deficit = consumption - agent.food;
            agent.food = 0;
            int starvationDeaths = std::max(1, (deficit + 1) / 2);
            if (deficit >= consumption) {
                starvationDeaths += agent.population / 10;
            }
            agent.population = SimUtils::ClampValue(agent.population - starvationDeaths, 0, 10000);
            agent.aggression = SimUtils::ClampValue(agent.aggression + 5, 0, 100);
            agent.ticksSinceLastCrisis = 0;
            sim.LogEvent(
                EventCategory::Civilization,
                agent.name + " lost " + std::to_string(starvationDeaths) +
                " lives to starvation (Pop: " + std::to_string(agent.population) + ")."
            );
            if (agent.population == 0) {
                sim.LogEvent(
                    EventCategory::Civilization,
                    "EXTINCTION: " + agent.name + " (" + agent.species + ") perished from famine."
                );
                for (size_t i = 0; i < sim.sectors.size(); ++i) {
                    if (sim.sectors[i].ownerAgentId == agent.id) {
                        sim.sectors[i].ownerAgentId = -1;
                    }
                }
                return;
            }
        }
        if (agent.homeSectorId >= 0 && agent.homeSectorId < static_cast<int>(sim.sectors.size())) {
            BiomeType homeBiome = sim.sectors[agent.homeSectorId].biome;
            if (homeBiome != agent.preferredBiome) {
                int adaptStep = PersonalitySystem::GetAdaptabilityStep(agent);
                agent.adaptability = SimUtils::ClampValue(agent.adaptability + adaptStep, 0, 100);
                if (agent.adaptability >= 100) {
                    agent.preferredBiome = homeBiome;
                    ++sim.totalAdaptations;
                    sim.LogEvent(
                        EventCategory::Nature,
                        agent.name + " adapted to thrive in " + sim.sectors[agent.homeSectorId].name + "."
                    );
                }
            }
        }
    }
}