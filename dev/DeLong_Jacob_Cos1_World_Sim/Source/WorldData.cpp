#include "WorldData.h"

Overseer::Overseer(int startingOP)
    : points(startingOP) {
}

int Overseer::GetPoints() const {
    return points;
}

void Overseer::EarnPoints(int amount) {
    if (amount > 0) {
        points += amount;
    }
}

bool Overseer::SpendPoints(int amount) {
    if (amount < 0 || points < amount) {
        return false;
    }
    points -= amount;
    return true;
}

AchievementTracker::AchievementTracker() {
    list.push_back({ "first_settlement", "First Spark", "A sentient race settles in the world.", 10, false });
    list.push_back({ "first_expansion", "Manifest Destiny", "A civilization claims an unclaimed sector.", 15, false });
    list.push_back({ "first_trade", "Merchant Roots", "Two civilizations complete a resource trade.", 15, false });
    list.push_back({ "first_conflict", "Blood & Iron", "The first raid breaks out between factions.", 15, false });
    list.push_back({ "pop_50", "Thriving Civilization", "A single faction reaches 50 population.", 20, false });
    list.push_back({ "biome_adapted", "Hardened Survivors", "A species adapts to a non-preferred biome.", 25, false });
    list.push_back({ "multi_species", "Crowded World", "Three or more sentient factions exist at once.", 20, false });
}

std::vector<AchievementItem> AchievementTracker::Evaluate(const WorldMilestoneStats& stats) {
    std::vector<AchievementItem> newlyUnlocked;
    AchievementItem unlockedItem;

    if (stats.activeAgents >= 1 && TryUnlock("first_settlement", unlockedItem)) {
        newlyUnlocked.push_back(unlockedItem);
    }
    if (stats.activeAgents >= 3 && TryUnlock("multi_species", unlockedItem)) {
        newlyUnlocked.push_back(unlockedItem);
    }
    if (stats.maxPopulation >= 50 && TryUnlock("pop_50", unlockedItem)) {
        newlyUnlocked.push_back(unlockedItem);
    }
    if (stats.totalExpansions >= 1 && TryUnlock("first_expansion", unlockedItem)) {
        newlyUnlocked.push_back(unlockedItem);
    }
    if (stats.totalTrades >= 1 && TryUnlock("first_trade", unlockedItem)) {
        newlyUnlocked.push_back(unlockedItem);
    }
    if (stats.totalRaids >= 1 && TryUnlock("first_conflict", unlockedItem)) {
        newlyUnlocked.push_back(unlockedItem);
    }
    if (stats.totalAdaptations >= 1 && TryUnlock("biome_adapted", unlockedItem)) {
        newlyUnlocked.push_back(unlockedItem);
    }

    return newlyUnlocked;
}

bool AchievementTracker::TryUnlock(const std::string& achievementId, AchievementItem& outUnlocked) {
    for (size_t i = 0; i < list.size(); ++i) {
        if (list[i].id == achievementId && !list[i].unlocked) {
            list[i].unlocked = true;
            outUnlocked = list[i];
            return true;
        }
    }
    return false;
}

const std::vector<AchievementItem>& AchievementTracker::GetAll() const {
    return list;
}

int AchievementTracker::GetUnlockedCount() const {
    int count = 0;
    for (size_t i = 0; i < list.size(); ++i) {
        if (list[i].unlocked) {
            ++count;
        }
    }
    return count;
}

int AchievementTracker::GetTotalCount() const {
    return static_cast<int>(list.size());
}

std::vector<BiomePreset> WorldCatalog::GetStarterBiomes() {
    std::vector<BiomePreset> catalog;
    catalog.push_back({ "Emerald Reach", BiomeType::Forest, 80, 40, 200, "High food regen, moderate timber" });
    catalog.push_back({ "Sunlit Steppe", BiomeType::Plains, 75, 35, 200, "Balanced food & open frontier" });
    catalog.push_back({ "Ironcrag Peaks", BiomeType::Mountains, 25, 90, 250, "High material regen, low food" });
    catalog.push_back({ "Misty Wetlands", BiomeType::Wetlands, 65, 45, 225, "Steady food & marsh resources" });
    catalog.push_back({ "Ashen Dunes", BiomeType::Desert, 15, 50, 175, "Harsh climate, moderate minerals" });
    return catalog;
}

std::vector<RacePreset> WorldCatalog::GetStarterRaces() {
    std::vector<RacePreset> catalog;
    catalog.push_back({
        "Sylvan Kin", "Elves", BiomeType::Forest, 20, 45, 300,
        3, 0, 0, 0,
        "+3 Food on Farm/Forage",
        "Thrives in Forests; peaceful gatherers"
        });
    catalog.push_back({
        "Stoneborn Clan", "Dwarves", BiomeType::Mountains, 35, 45, 300,
        0, 3, 0, 1,
        "+3 Materials on Fortify, +1 Combat",
        "Thrives in Mountains; sturdy builders"
        });
    catalog.push_back({
        "Plainswalkers", "Humans", BiomeType::Plains, 30, 65, 275,
        1, 1, 3, 0,
        "+3 Trade Bonus, +1 Food/Mat",
        "Thrives in Plains; adaptable traders"
        });
    catalog.push_back({
        "Tideborn Collective", "Nereids", BiomeType::Wetlands, 25, 50, 300,
        2, 0, 2, 0,
        "+2 Food, +2 Trade Bonus",
        "Thrives in Wetlands; steady riverfolk"
        });
    catalog.push_back({
        "Sunforged Nomads", "Dune-Kin", BiomeType::Desert, 45, 70, 275,
        0, 2, 0, 4,
        "+4 Combat Power, +2 Materials",
        "Thrives in Deserts; hardy desert raiders"
        });
    return catalog;
}

std::string WorldCatalog::BiomeToString(BiomeType type) {
    switch (type) {
    case BiomeType::Forest:    return "Forest";
    case BiomeType::Plains:    return "Plains";
    case BiomeType::Mountains: return "Mountains";
    case BiomeType::Desert:    return "Desert";
    case BiomeType::Wetlands:  return "Wetlands";
    }
    return "Unknown";
}

int WorldCatalog::GetBaseFoodRegen(BiomeType type) {
    switch (type) {
    case BiomeType::Forest:    return 7;
    case BiomeType::Plains:    return 7;
    case BiomeType::Mountains: return 2;
    case BiomeType::Desert:    return 1;
    case BiomeType::Wetlands:  return 5;
    }
    return 4;
}

int WorldCatalog::GetBaseMaterialRegen(BiomeType type) {
    switch (type) {
    case BiomeType::Forest:    return 3;
    case BiomeType::Plains:    return 2;
    case BiomeType::Mountains: return 6;
    case BiomeType::Desert:    return 3;
    case BiomeType::Wetlands:  return 3;
    }
    return 2;
}
