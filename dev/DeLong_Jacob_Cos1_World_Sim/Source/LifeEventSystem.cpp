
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

    bool isElf = (speciesName == "Elf" || speciesName == "Elves");
    bool isDwarf = (speciesName == "Dwarf" || speciesName == "Dwarves");
    bool isHuman = (speciesName == "Human" || speciesName == "Humans");

    // Humans trigger chaotic life events more frequently than other species
    unsigned int threshold = isHuman ? 38u : 28u;
    if (roll >= threshold) {
        return result;
    }

    std::vector<LifeEventResult> pool;

    // --- SPECIES-SPECIFIC PERSONALITY EVENTS ---
    if (isElf) {
        pool.push_back({
            true,
            "Scholars of the " + factionName + " published a treatise in " + regionName +
            " explaining why every other civilization is mismanaging the continent.",
            0, 0, 0, 2, false
            });
        if (!rivalName.empty()) {
            pool.push_back({
                true,
                "Envoys from the " + factionName + " visited " + rivalName +
                " solely to critique their architecture and sigh disapprovingly.",
                0, 0, 0, 4, false
                });
        }
        if (!allyName.empty()) {
            pool.push_back({
                true,
                "Elven tutors from " + factionName + " offered unsolicited lessons on etiquette to the " + allyName + ".",
                0, 0, 2, 1, false
                });
        }
    }
    else if (isDwarf) {
        pool.push_back({
            true,
            "A massive tavern brawl in " + regionName + " ended with the " + factionName +
            " singing loudly and forging two extra crates of weapons.",
            0, -2, 5, 3, false
            });
        pool.push_back({
            true,
            "Master brewers of the " + factionName + " unveiled a lethal new mushroom stout in " + regionName + ".",
            0, 4, 0, -2, false
            });
        if (!rivalName.empty()) {
            pool.push_back({
                true,
                "Drunken miners of the " + factionName + " carved insults about the " + rivalName +
                " into the cliffs of " + regionName + ".",
                0, 0, 0, 5, false
                });
        }
    }
    else if (isHuman) {
        pool.push_back({
            true,
            "An ambitious alchemist in " + regionName + " tried to transmute mud into gold and blew up a granary for the " + factionName + ".",
            -1, -6, 0, 4, true
            });
        pool.push_back({
            true,
            "Citizens of the " + factionName + " nearly started a civil war in " + regionName +
            " over a three-copper bridge tax before getting distracted.",
            -1, 0, -3, 6, true
            });
        pool.push_back({
            true,
            "Opportunistic smugglers from " + factionName + " sold 'authentic ancient relics' to passing travelers in " + regionName + ".",
            0, 4, 4, 2, false
            });
    }

    // --- GENERAL CONTEXTUAL EVENTS ---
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

    if (!allyName.empty()) {
        pool.push_back({
            true,
            "Artisans from the " + allyName + " visited " + regionName +
            ", sharing tools and stories with the " + factionName + ".",
            0, 3, 3, -3, false
            });
    }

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

    if (food <= population / 2) {
        pool.push_back({
            true,
            "Spoiled grain stores sparked panic in " + regionName +
            ", testing the resolve of the " + factionName + ".",
            -1, -4, 0, 4, true
            });
    }

    unsigned int pick = (HashState(currentTick + 7, agentId, materials, aggression) >> 8) %
        static_cast<unsigned int>(pool.size());
    return pool[pick];
}


