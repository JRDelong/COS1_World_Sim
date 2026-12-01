
#include "LifeEventSystem.h"
#include <vector>

unsigned int LifeEventSystem::HashState(int tick, int agentId, int pop, int food) const {
    unsigned int h = static_cast<unsigned int>(tick * 2654435761u);
    h ^= static_cast<unsigned int>((agentId + 11) * 2246822519u);
    h ^= static_cast<unsigned int>((pop + 37) * 3266489917u);
    h ^= static_cast<unsigned int>((food + 53) * 668265263u);
    h ^= (h >> 15);
    return h;
}

LifeEventResult LifeEventSystem::TryGenerateEvent(
    int currentTick,
    int agentId,
    const std::string& factionName,
    const std::string& speciesName,
    const std::string& regionName,
    const std::string& biomeName,
    int population,
    int food,
    int materials,
    int aggression,
    int ticksSinceLastCrisis,
    const std::string& currentGoalName,
    const std::string& allyName,
    const std::string& rivalName
) const {
    LifeEventResult result;
    unsigned int roll = HashState(currentTick, agentId, population, food) % 100u;

    // ~28% base chance per tick so the Chronicle stays meaningful without spam
    if (roll >= 28u) {
        return result;
    }

    std::vector<LifeEventResult> pool;

    // 1. Post-Crisis Recovery & Grief Events
    if (ticksSinceLastCrisis <= 3) {
        pool.push_back({
            true,
            "Elders of the " + factionName + " held a solemn vigil in " + regionName +
            " to honor those lost in recent turmoil.",
            0, 0, 0, -2, false
            });
        pool.push_back({
            true,
            "Craftsmen of the " + factionName + " reinforced watchtowers and barricades across " + regionName + ".",
            0, 0, 4, 2, false
            });
    }

    // 2. Rival-Reactive Events
    if (!rivalName.empty()) {
        pool.push_back({
            true,
            "Scouts of the " + factionName + " spotted " + rivalName +
            " warbands near the borders of " + regionName + ", stoking fear and anger.",
            0, 0, 0, 5, false
            });
        if (aggression >= 55) {
            pool.push_back({
                true,
                "Young warriors of the " + factionName + " demanded vengeance against the " + rivalName + ".",
                0, 0, 0, 4, false
                });
        }
    }

    // 3. Ally-Reactive Events
    if (!allyName.empty()) {
        pool.push_back({
            true,
            "Artisans from the " + allyName + " visited " + regionName +
            ", sharing tools and stories with the " + factionName + ".",
            0, 3, 3, -3, false
            });
    }

    // 4. Goal & Resource-Reactive Events
    if (currentGoalName == "Expanding") {
        pool.push_back({
            true,
            "Pioneers of the " + factionName + " blazed new trails out of " + regionName +
            ", charting the wild " + biomeName + " frontier.",
            1, 0, 0, 0, false
            });
    }
    else if (currentGoalName == "Farming" || currentGoalName == "Foraging") {
        pool.push_back({
            true,
            "A sudden warm rain blessed the " + biomeName + " soils of " + regionName +
            ", yielding an unexpected surplus for the " + factionName + ".",
            0, 8, 0, -1, false
            });
    }
    else if (currentGoalName == "Fortifying" && materials >= 25) {
        pool.push_back({
            true,
            "Stonewrights of the " + factionName + " raised a grand hall in " + regionName +
            ", inspiring pride across the settlement.",
            1, 0, -5, -2, false
            });
    }

    // 5. Hunger / Scarcity Crisis Event
    if (food <= population / 2) {
        pool.push_back({
            true,
            "Spoiled grain stores sparked panic in " + regionName +
            ", testing the resolve of the " + factionName + ".",
            -1, -4, 0, 4, true
            });
    }

    // 6. General Lived-Experience Fallback Events
    pool.push_back({
        true,
        "A disagreement broke out between members of the " + factionName +
        " over a minor matter in " + regionName + ". Tempers soon cooled.",
        0, 0, 0, 1, false
        });
    pool.push_back({
        true,
        "A member of the " + factionName + " (" + speciesName +
        ") went for a quiet walk through " + regionName + ", taking in the sights of the " + biomeName + ".",
        0, 0, 0, -1, false
        });

    unsigned int pick = (HashState(currentTick + 7, agentId, materials, aggression) >> 8) %
        static_cast<unsigned int>(pool.size());
    return pool[pick];
}

