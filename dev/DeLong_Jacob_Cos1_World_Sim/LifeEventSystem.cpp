#include "LifeEventSystem.h"


#include "LifeEventSystem.h"

#include <algorithm>
#include <cctype>

LifeEventSystem::LifeEventSystem()
    : randomEngine(std::random_device{}()) {
}

int LifeEventSystem::RandomInt(int minimum, int maximum) {
    std::uniform_int_distribution<int> distribution(minimum, maximum);
    return distribution(randomEngine);
}

bool LifeEventSystem::ContainsIgnoreCase(
    const std::string& value,
    const std::string& search
) const {
    std::string a = value;
    std::string b = search;

    std::transform(a.begin(), a.end(), a.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    std::transform(b.begin(), b.end(), b.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    return a.find(b) != std::string::npos;
}

LifeEventResult LifeEventSystem::TryGenerateEvent(
    int currentTick,
    int agentId,
    const std::string& civilizationName,
    const std::string& speciesName,
    const std::string& sectorName,
    const std::string& biomeName,
    int population,
    int food,
    int materials,
    int aggression
) {
    LifeEventResult result;

    if (population <= 0 || agentId < 0) {
        return result;
    }

    auto cooldown = nextAllowedEventTick.find(agentId);

    if (cooldown != nextAllowedEventTick.end() &&
        currentTick < cooldown->second) {
        return result;
    }

    // Only a 16% chance of a life event on an eligible tick.
    if (RandomInt(1, 100) > 16) {
        return result;
    }

    nextAllowedEventTick[agentId] = currentTick + RandomInt(3, 6);

    std::string member = "A member of the " + civilizationName;

    if (!speciesName.empty()) {
        member += " (" + speciesName + ")";
    }

    bool nearRiver = ContainsIgnoreCase(biomeName, "river");
    bool nearForest = ContainsIgnoreCase(biomeName, "forest") ||
        ContainsIgnoreCase(biomeName, "woodland");
    bool nearMountain = ContainsIgnoreCase(biomeName, "mountain") ||
        ContainsIgnoreCase(biomeName, "highland");

    int eventType = RandomInt(0, 9);

    // Context-sensitive event selection.
    if (food < 8 && RandomInt(1, 100) <= 65) {
        eventType = 4;
    }
    else if (nearRiver && RandomInt(1, 100) <= 25) {
        eventType = 3;
    }
    else if (population >= 8 && food >= population &&
        RandomInt(1, 100) <= 20) {
        eventType = 8;
    }
    else if (materials < 5 && RandomInt(1, 100) <= 20) {
        eventType = 6;
    }
    else if (aggression >= 70 && RandomInt(1, 100) <= 20) {
        eventType = 7;
    }

    switch (eventType) {
    case 0:
        result.message = member +
            " went for a quiet walk through " + sectorName +
            ", taking in the sights beyond the settlement.";
        break;

    case 1:
        result.message = member +
            " spent part of the day talking with neighbors. "
            "The gathering ended in laughter.";
        break;

    case 2:
        if (nearForest) {
            result.message = member +
                " wandered beneath the trees near " + sectorName +
                " and returned with stories of unfamiliar animal tracks.";
        }
        else if (nearMountain) {
            result.message = member +
                " climbed a nearby rise overlooking " + sectorName +
                " before returning home.";
        }
        else {
            result.message = member +
                " explored the outskirts of " + sectorName +
                " and discovered a place they had never visited before.";
        }
        break;

    case 3:
        if (nearRiver) {
            result.message = member +
                " slipped on the wet riverbank near " + sectorName +
                " and fell into the water. They managed to reach shore, "
                "but lost some of the food they were carrying.";
        }
        else {
            result.message = member +
                " slipped on uneven ground near " + sectorName +
                " and returned home sore and shaken.";
        }

        result.foodDelta = -2;
        break;

    case 4:
        result.message = member +
            " found a patch of edible berries and wild plants near " +
            sectorName +
            " and brought some back to the settlement.";

        result.foodDelta = 3;
        break;

    case 5:
        result.message = member +
            " noticed that a neighbor was struggling and stopped to help. "
            "Their small act of kindness lifted the settlement's spirits.";
        break;

    case 6:
        if (nearForest) {
            result.message = member +
                " discovered useful fallen branches and materials "
                "while exploring the woodland around " + sectorName + ".";
        }
        else {
            result.message = member +
                " found useful materials near " + sectorName +
                " while exploring the surrounding land.";
        }

        result.materialsDelta = 2;
        break;

    case 7:
        result.message =
            "A disagreement broke out between members of the " +
            civilizationName +
            " over a minor matter. The argument soon passed, "
            "though tempers remain a little strained.";

        result.aggressionDelta = 1;
        break;

    case 8:
        if (population >= 8 && food >= population) {
            result.message =
                "There was joyful news among the " +
                civilizationName +
                ": a new child was welcomed into the community.";

            result.populationDelta = 1;
        }
        else {
            result.message = member +
                " spent the evening telling stories around the fire "
                "while others listened.";
        }
        break;

    case 9:
        if (population > 5 && food < population) {
            result.message =
                "Several members of the " + civilizationName +
                " have been feeling unwell as supplies run low. "
                "The community has slowed its activities while they recover.";

            result.populationDelta = -1;
        }
        else {
            result.message = member +
                " noticed an unusual change in the weather over " +
                sectorName +
                " and warned others to secure their belongings.";
        }
        break;
    }

    result.occurred = true;
    return result;
}

