#include "Store.h"

Store::Store() {
    // Starter unlocks for a new session
    unlockedBiomes.insert(GetBiomeID(BiomeType::Forest));

    std::vector<RacePreset> races = WorldCatalog::GetStarterRaces();
    if (!races.empty()) {
        unlockedRaces.insert(GetRaceID(races[0]));
    }
}

bool Store::PurchaseRace(std::size_t index, Overseer& overseer, std::string& outStatus) {
    std::vector<RacePreset> races = WorldCatalog::GetStarterRaces();
    if (index >= races.size()) {
        outStatus = "Invalid race selection.";
        return false;
    }

    const RacePreset& selected = races[index];
    if (IsRaceUnlocked(selected)) {
        outStatus = selected.factionName + " is already unlocked!";
        return false;
    }

    if (!overseer.SpendPoints(selected.costOP)) {
        outStatus = "Not enough Overseer Points! Need " + std::to_string(selected.costOP) + " OP.";
        return false;
    }

    unlockedRaces.insert(GetRaceID(selected));
    outStatus = "Unlocked " + selected.factionName + " (" + selected.speciesName + ")!";
    return true;
}

bool Store::PurchaseBiome(std::size_t index, Overseer& overseer, std::string& outStatus) {
    std::vector<BiomePreset> biomes = WorldCatalog::GetStarterBiomes();
    if (index >= biomes.size()) {
        outStatus = "Invalid biome selection.";
        return false;
    }

    const BiomePreset& selected = biomes[index];
    if (IsBiomeUnlocked(selected.type)) {
        outStatus = WorldCatalog::BiomeToString(selected.type) + " is already unlocked!";
        return false;
    }

    if (!overseer.SpendPoints(selected.costOP)) {
        outStatus = "Not enough Overseer Points! Need " + std::to_string(selected.costOP) + " OP.";
        return false;
    }

    unlockedBiomes.insert(GetBiomeID(selected.type));
    outStatus = "Unlocked " + WorldCatalog::BiomeToString(selected.type) + " biomes!";
    return true;
}

bool Store::IsRaceUnlocked(const RacePreset& race) const {
    return unlockedRaces.find(GetRaceID(race)) != unlockedRaces.end();
}

bool Store::IsBiomeUnlocked(BiomeType biome) const {
    return unlockedBiomes.find(GetBiomeID(biome)) != unlockedBiomes.end();
}

std::string Store::GetRaceID(const RacePreset& race) const {
    return race.factionName + "_" + race.speciesName;
}

int Store::GetBiomeID(BiomeType biome) const {
    return static_cast<int>(biome);
}

