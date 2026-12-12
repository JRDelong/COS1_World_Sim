#include "CombatSystem.h"
#include "DiplomacySystem.h"
#include "Sim.h"
#include "SimUtils.h"
#include <algorithm>
#include <string>
#include "DiplomacySystem.h"

namespace CombatSystem {

    void ResolveRaid(Sim& sim, Agent& attacker, Sector& target) {
        int defenderId = target.ownerAgentId;
        if (defenderId < 0 ||
            defenderId >= static_cast<int>(sim.agents.size()) ||
            defenderId == attacker.id) {
            return;
        }

        Agent& defender = sim.agents[defenderId];
        if (defender.population <= 0 || attacker.population <= 0) {
            return;
        }

        ++sim.totalRaids;
        defender.lastAttackerId = attacker.id;
        defender.ticksSinceLastCrisis = 0;
        DiplomacySystem::ModifyRelation(attacker, defender, -25);

        int roll = SimUtils::ComputeDeterministicRoll(
            sim.currentTick,
            attacker.id * 17 + defender.id * 31
        );

        int attackPower =
            (attacker.population / 4) + (attacker.aggression / 15) + attacker.combatBonus + (roll % 4);

        int defensePower =
            (defender.population / 4) + (defender.materials / 6) + defender.combatBonus + ((100 - roll) % 4);

        int defenderDeaths = std::max(1, attackPower - (defensePower / 3));
        int attackerDeaths = std::max(1, (defensePower / 2) - (attackPower / 4));

        defenderDeaths = std::min(defenderDeaths, std::max(1, defender.population / 2));
        attackerDeaths = std::min(attackerDeaths, std::max(1, attacker.population / 3));

        if (attackPower > defensePower) {
            defender.population = SimUtils::ClampValue(defender.population - defenderDeaths, 0, 10000);
            attacker.population = SimUtils::ClampValue(attacker.population - attackerDeaths, 0, 10000);

            int stolenFood = std::min(defender.food, std::max(5, attacker.population / 3));
            int stolenMat = std::min(defender.materials, 5);

            defender.food -= stolenFood;
            attacker.food += stolenFood;
            defender.materials -= stolenMat;
            attacker.materials += stolenMat;

            sim.LogEvent(
                EventCategory::Conflict,
                "Raid bloodshed in " + target.name + "! " + attacker.name + " lost " +
                std::to_string(attackerDeaths) + " warriors while " + defender.name +
                " suffered " + std::to_string(defenderDeaths) + " casualties and lost " +
                std::to_string(stolenFood) + " food."
            );

            if (defender.population == 0 || target.id != defender.homeSectorId) {
                target.ownerAgentId = attacker.id;

                sim.LogEvent(
                    EventCategory::Conflict,
                    "The " + attacker.name + " drove the " + defender.name +
                    " from " + target.name + " and seized control of the region."
                );
            }
        }
        else {
            int failedAttackerDeaths = std::min(
                std::max(2, attackerDeaths + 2),
                std::max(1, attacker.population / 2)
            );
            int repelledDefenderDeaths = std::min(
                std::max(1, defenderDeaths / 2),
                std::max(1, defender.population / 4)
            );

            attacker.population = SimUtils::ClampValue(attacker.population - failedAttackerDeaths, 0, 10000);
            defender.population = SimUtils::ClampValue(defender.population - repelledDefenderDeaths, 0, 10000);
            attacker.aggression = SimUtils::ClampValue(attacker.aggression - 10, 0, 100);

            sim.LogEvent(
                EventCategory::Conflict,
                "The " + defender.name + " repelled a raid on " + target.name +
                " by the " + attacker.name + " (" + std::to_string(failedAttackerDeaths) +
                " attackers slain, " + std::to_string(repelledDefenderDeaths) + " defenders lost)."
            );
        }

        if (defender.population <= 0) {
            defender.population = 0;
            for (size_t s = 0; s < sim.sectors.size(); ++s) {
                if (sim.sectors[s].ownerAgentId == defender.id) {
                    sim.sectors[s].ownerAgentId = -1;
                }
            }
            sim.LogEvent(
                EventCategory::Civilization,
                "EXTINCTION: The " + defender.name + " (" + defender.species + ") were wiped out in war."
            );
        }

        if (attacker.population <= 0) {
            attacker.population = 0;
            for (size_t s = 0; s < sim.sectors.size(); ++s) {
                if (sim.sectors[s].ownerAgentId == attacker.id) {
                    sim.sectors[s].ownerAgentId = -1;
                }
            }
            sim.LogEvent(
                EventCategory::Civilization,
                "EXTINCTION: The " + attacker.name + " (" + attacker.species + ") perished during their assault."
            );
        }
    }
}
