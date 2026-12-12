#include "DiplomacySystem.h"
#include "Sim.h"
#include "SimUtils.h"

namespace DiplomacySystem {

    int GetRelation(const Agent& a, int otherId) {
        auto it = a.relations.find(otherId);
        return (it != a.relations.end()) ? it->second : 0;
    }

    void ModifyRelation(Agent& a, Agent& b, int delta) {
        a.relations[b.id] = SimUtils::ClampValue(GetRelation(a, b.id) + delta, -100, 100);
        b.relations[a.id] = SimUtils::ClampValue(GetRelation(b, a.id) + delta, -100, 100);
    }

    void ProcessInterFactionReactions(Sim& sim) {
        for (size_t i = 0; i < sim.agents.size(); ++i) {
            Agent& actor = sim.agents[i];
            if (actor.population <= 0) {
                continue;
            }

            if (actor.food == 0) {
                for (size_t j = 0; j < sim.agents.size(); ++j) {
                    if (i == j || sim.agents[j].population <= 0) {
                        continue;
                    }
                    Agent& neighbor = sim.agents[j];
                    int rel = GetRelation(actor, neighbor.id);

                    if (rel >= 35 && neighbor.food >= 60) {
                        neighbor.food -= 15;
                        actor.food += 15;
                        ModifyRelation(actor, neighbor, 15);
                        sim.LogEvent(
                            EventCategory::Civilization,
                            "Seeing the " + actor.name + " starving, the " + neighbor.name +
                            " dispatched an emergency caravan of food!"
                        );
                        break;
                    }

                    if (rel >= -10 && neighbor.food >= 50 && actor.population > 8) {
                        actor.population -= 2;
                        neighbor.population += 2;
                        neighbor.adaptability = SimUtils::ClampValue(neighbor.adaptability + 1, 0, 100);
                        sim.LogEvent(
                            EventCategory::Civilization,
                            "Famine drove families from the " + actor.name +
                            " to seek refuge among the " + neighbor.name + "."
                        );
                        break;
                    }
                }
            }

            if (sim.currentTick % 6 == 0 && actor.food >= 50) {
                for (size_t j = i + 1; j < sim.agents.size(); ++j) {
                    if (sim.agents[j].population > 0 && sim.agents[j].food >= 50 &&
                        GetRelation(actor, sim.agents[j].id) >= 60) {
                        actor.aggression = SimUtils::ClampValue(actor.aggression - 4, 0, 100);
                        sim.agents[j].aggression = SimUtils::ClampValue(sim.agents[j].aggression - 4, 0, 100);
                        sim.LogEvent(
                            EventCategory::Civilization,
                            "The " + actor.name + " and " + sim.agents[j].name +
                            " celebrated a grand festival of friendship, easing tensions across the realm."
                        );
                        break;
                    }
                }
            }
        }
    }
}
