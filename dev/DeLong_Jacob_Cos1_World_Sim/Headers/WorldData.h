#pragma once
#include <string>
#include <vector>


enum class BiomeType {
    Forest,
    Plains,
    Mountains,
    Desert,
    Wetlands
};

struct BiomePreset {
    std::string name;
    BiomeType type = BiomeType::Plains;
    int initialFood = 50;
    int initialMaterials = 50;
    int costOP = 200;
    std::string summary;
};

struct RacePreset {
    std::string factionName;
    std::string speciesName;
    BiomeType preferredBiome = BiomeType::Plains;
    int startingAggression = 30;
    int startingAdaptability = 50;
    int costOP = 300;

    int foodBonus = 0;
    int materialBonus = 0;
    int tradeBonus = 0;
    int combatBonus = 0;
    std::string bonusSummary;
    std::string summary;
};


struct AchievementItem {
    std::string id;
    std::string title;
    std::string description;
    int rewardPoints = 0;
    bool unlocked = false;
};

struct WorldMilestoneStats {
    int activeAgents = 0;
    int maxPopulation = 0;
    int totalSectors = 0;
    int totalExpansions = 0;
    int totalTrades = 0;
    int totalRaids = 0;
    int totalAdaptations = 0;
};

class Overseer {
public:
    explicit Overseer(int startingOP = 1000);

    int GetPoints() const;
    void EarnPoints(int amount);
    bool SpendPoints(int amount);

private:
    int points = 1000;
};

class AchievementTracker {
public:
    AchievementTracker();

    std::vector<AchievementItem> Evaluate(const WorldMilestoneStats& stats);
    bool TryUnlock(const std::string& achievementId, AchievementItem& outUnlocked);

    const std::vector<AchievementItem>& GetAll() const;
    int GetUnlockedCount() const;
    int GetTotalCount() const;

private:
    std::vector<AchievementItem> list;
};

class WorldCatalog {
public:
    static std::vector<BiomePreset> GetStarterBiomes();
    static std::vector<RacePreset> GetStarterRaces();
    static std::string BiomeToString(BiomeType type);
    static int GetBaseFoodRegen(BiomeType type);
    static int GetBaseMaterialRegen(BiomeType type);
};
