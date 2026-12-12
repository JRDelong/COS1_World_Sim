#include <algorithm>
#include <string>
#include "PersonalitySystem.h"
#include "DiplomacySystem.h"
#include "Sim.h"
#include "SimUtils.h"

namespace PersonalitySystem {

    PersonalityArchetype ResolveArchetype(const Agent& agent) {
        if (agent.personality != PersonalityArchetype::Standard) {
            return agent.personality;
        }
        if (agent.species == "Elf" || agent.species == "Elves") {
            return PersonalityArchetype::Condescending;
        }
        if (agent.species == "Dwarf" || agent.species == "Dwarves") {
            return PersonalityArchetype::Belligerent;
        }
        if (agent.species == "Human" || agent.species == "Humans") {
            return PersonalityArchetype::Chaotic;
        }
        return PersonalityArchetype::Standard;
    }

    std::string GetStatusTag(const Agent& agent) {
        PersonalityArchetype archetype = ResolveArchetype(agent);
        if (archetype == PersonalityArchetype::Condescending) {
            return "[Smug]";
        }
        if (archetype == PersonalityArchetype::Belligerent) {
            if (agent.boozeSupply <= 0) {
                return "[SOBER & FURIOUS]";
            }
            return "[Tipsy | Ale: " + std::to_string(agent.boozeSupply) + "]";
        }
        if (archetype == PersonalityArchetype::Chaotic) {
            return "[Unstable]";
        }
        return "";
    }

    int GetGuidanceComplianceMod(const Agent& agent, AgentGoal whisper) {
        PersonalityArchetype archetype = ResolveArchetype(agent);
        if (archetype == PersonalityArchetype::Condescending) {
            return -15; // Elves think they know better than a god
        }
        if (archetype == PersonalityArchetype::Belligerent) {
            int mod = 0;
            if (whisper == AgentGoal::Raid || whisper == AgentGoal::Fortify) {
                mod += 20;
            }
            if (agent.boozeSupply <= 0) {
                mod -= 25; // Too cranky to listen
            }
            return mod;
        }
        if (archetype == PersonalityArchetype::Chaotic) {
            if (whisper == AgentGoal::Expand || whisper == AgentGoal::Raid) {
                return 15;
            }
            return -15; // Impatient with boring tasks
        }
        return 0;
    }

    std::string GetGuidanceRefusalLog(const Agent& agent, AgentGoal whisper) {
        PersonalityArchetype archetype = ResolveArchetype(agent);
        std::string goalName = SimUtils::GoalToString(whisper);

        if (archetype == PersonalityArchetype::Condescending) {
            return agent.name + " scoffed at the Overseer's guidance to " + goalName +
                ", insisting their centuries of wisdom knew better.";
        }
        if (archetype == PersonalityArchetype::Belligerent) {
            return agent.name + " belched loudly and ignored the Overseer's whisper to " + goalName + ".";
        }
        if (archetype == PersonalityArchetype::Chaotic) {
            return agent.name + " got distracted mid-prayer and completely forgot the Overseer's guidance to " + goalName + ".";
        }
        return agent.name + " ignored the Overseer's guidance to " + goalName + " and followed its own instincts.";
    }

    bool ShouldTriggerSobrietyRaid(const Agent& agent) {
        return ResolveArchetype(agent) == PersonalityArchetype::Belligerent &&
            agent.boozeSupply <= 0 &&
            agent.population >= 14;
    }

    int GetExpandMaterialCost(const Agent& agent) {
        PersonalityArchetype archetype = ResolveArchetype(agent);
        if (archetype == PersonalityArchetype::Condescending) return 35;
        if (archetype == PersonalityArchetype::Chaotic) return 15;
        return 20;
    }

    int GetExpandComfortMaterials(const Agent& agent) {
        PersonalityArchetype archetype = ResolveArchetype(agent);
        if (archetype == PersonalityArchetype::Condescending) return 55;
        if (archetype == PersonalityArchetype::Chaotic) return 22;
        return 40;
    }

    int GetRaidAggressionFloor(const Agent& agent) {
        PersonalityArchetype archetype = ResolveArchetype(agent);
        if (archetype == PersonalityArchetype::Chaotic) return 45;
        if (archetype == PersonalityArchetype::Condescending) return 70;
        return 60;
    }

    int GetMinTradeRelation(const Agent& agent) {
        if (ResolveArchetype(agent) == PersonalityArchetype::Condescending) {
            return 10; // Elves refuse to trade with neighbors they look down on
        }
        return -20;
    }

    int GetFortifyMaterialBonus(const Agent& agent) {
        if (ResolveArchetype(agent) == PersonalityArchetype::Belligerent && agent.boozeSupply > 3) {
            return 3; // Happy, buzzed dwarves mine and build faster
        }
        return 0;
    }

    int GetAdaptabilityStep(const Agent& agent) {
        if (ResolveArchetype(agent) == PersonalityArchetype::Chaotic) {
            return 2; // Humans adapt recklessly fast to anywhere
        }
        return 1;
    }

    void OnExpand(Sim& sim, Agent& agent, Sector& target) {
        PersonalityArchetype archetype = ResolveArchetype(agent);

        if (archetype == PersonalityArchetype::Chaotic) {
            int mishapRoll = SimUtils::ComputeDeterministicRoll(sim.currentTick, agent.id * 17 + target.id);
            if (mishapRoll < 35) {
                agent.population = SimUtils::ClampValue(agent.population - 3, 1, 10000);
                target.materialSupply = SimUtils::ClampValue(target.materialSupply - 12, 0, 1000);
                agent.ticksSinceLastCrisis = 0;
                sim.LogEvent(
                    EventCategory::Conflict,
                    agent.name + " recklessly colonized " + target.name +
                    ", accidentally collapsed a mine shaft, and blamed the nearest border!"
                );
                return;
            }
            sim.LogEvent(
                EventCategory::Civilization,
                agent.name + " aggressively claimed " + target.name +
                " without surveying the terrain first."
            );
            return;
        }

        if (archetype == PersonalityArchetype::Condescending) {
            sim.LogEvent(
                EventCategory::Civilization,
                agent.name + " gracefully claimed " + target.name +
                " to 'preserve it from lesser hands.'"
            );
            return;
        }

        if (archetype == PersonalityArchetype::Belligerent) {
            sim.LogEvent(
                EventCategory::Civilization,
                agent.name + " stomped into " + target.name +
                ", planted a flag, and immediately started digging."
            );
            return;
        }

        sim.LogEvent(
            EventCategory::Civilization,
            "The " + agent.name + " settlement spread into " + target.name +
            ", claiming new ground for its people."
        );
    }

    void OnTrade(Sim& sim, Agent& agent, Agent& partner, int tradeBonus) {
        PersonalityArchetype archetype = ResolveArchetype(agent);

        if (archetype == PersonalityArchetype::Condescending) {
            // Elves send stingier food, take full materials, and insult the partner's competence
            agent.food -= 12;
            partner.food += 12 + tradeBonus;
            partner.materials -= 10;
            agent.materials += 10 + tradeBonus;
            ++sim.totalTrades;

            int relA = DiplomacySystem::GetRelation(agent, partner.id);
            int relB = DiplomacySystem::GetRelation(partner, agent.id);
            agent.relations[partner.id] = SimUtils::ClampValue(relA - 4, -100, 100);
            partner.relations[agent.id] = SimUtils::ClampValue(relB - 4, -100, 100);

            if (ResolveArchetype(partner) == PersonalityArchetype::Belligerent) {
                partner.grudgeCount += 1;
            }

            sim.LogEvent(
                EventCategory::Civilization,
                agent.name + " sent meager rations to " + partner.name +
                " alongside a 30-page scroll critiquing their primitive tools."
            );
            return;
        }

        if (archetype == PersonalityArchetype::Belligerent) {
            agent.food -= 15;
            partner.food += 15 + tradeBonus;
            partner.materials -= 10;
            agent.materials += 10 + tradeBonus;
            agent.boozeSupply += 2; // Traded for a few casks on the side
            ++sim.totalTrades;

            sim.LogEvent(
                EventCategory::Civilization,
                agent.name + " barked insults at " + partner.name +
                " merchants, spat on the ground, and sealed a profitable trade."
            );
            return;
        }

        if (archetype == PersonalityArchetype::Chaotic) {
            agent.food -= 15;
            partner.food += 15 + tradeBonus;
            partner.materials -= 10;
            agent.materials += 10 + tradeBonus;
            ++sim.totalTrades;

            sim.LogEvent(
                EventCategory::Civilization,
                agent.name + " swapped questionable crates with " + partner.name +
                " and told them not to open the lids until next week."
            );
            return;
        }

        agent.food -= 15;
        partner.food += 15 + tradeBonus;
        partner.materials -= 10;
        agent.materials += 10 + tradeBonus;
        ++sim.totalTrades;
        sim.LogEvent(
            EventCategory::Civilization,
            "Travelers from the " + agent.name +
            " met with members of the " + partner.name +
            " and exchanged supplies."
        );
    }

    void OnFortify(Sim& sim, Agent& agent) {
        if (ResolveArchetype(agent) == PersonalityArchetype::Chaotic) {
            int fireRoll = SimUtils::ComputeDeterministicRoll(sim.currentTick, agent.id * 43 + agent.materials);
            if (fireRoll < 18 && agent.materials >= 10) {
                agent.materials -= 8;
                sim.LogEvent(
                    EventCategory::Civilization,
                    agent.name + " tried an experimental forge shortcut and burned down half their stockpile."
                );
            }
        }
    }
    void OnPreRaid(Agent& agent) {
        if (ResolveArchetype(agent) == PersonalityArchetype::Belligerent && agent.boozeSupply <= 0) {
            agent.boozeSupply += 4; // Looted casks during the raid
            agent.grudgeCount = std::max(0, agent.grudgeCount - 1);
        }
    }
    void ProcessTickUpkeep(Sim& sim, Agent& agent) {
        if (agent.population <= 0) {
            return;
        }
        PersonalityArchetype archetype = ResolveArchetype(agent);
        if (archetype == PersonalityArchetype::Belligerent) {
            if (agent.boozeSupply > 0) {
                agent.boozeSupply -= 1;
                if (sim.currentTick % 6 == 0) {
                    agent.aggression = SimUtils::ClampValue(agent.aggression + 2, 0, 100);
                    sim.LogEvent(
                        EventCategory::Civilization,
                        agent.name + " threw a rowdy tavern brawl and hurled drunken insults toward neighboring borders."
                    );
                }
            }
            else {
                if (agent.food >= 12) {
                    agent.food -= 8;
                    agent.boozeSupply += 5;
                    sim.LogEvent(
                        EventCategory::Civilization,
                        agent.name + " ran dry of ale and hurriedly fermented emergency grain rations."
                    );
                }
                else {
                    agent.aggression = SimUtils::ClampValue(agent.aggression + 6, 0, 100);
                    agent.grudgeCount += 1;
                    sim.LogEvent(
                        EventCategory::Conflict,
                        agent.name + " is completely sober and furious, adding a new grudge to the ledger!"
                    );
                }
            }
        }
    }
}