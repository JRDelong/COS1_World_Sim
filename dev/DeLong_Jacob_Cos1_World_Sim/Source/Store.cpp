#include "Store.h"
#include <fstream>

Store::Store(const std::string& saveFile)
    : saveFile(saveFile) {
    if (!Load()) {
        // Ensure the player always has at least one starter biome and race unlocked
        unlockedBiomes.insert(GetBiomeID(BiomeType::Forest));
        std::vector<RacePreset> races = WorldCatalog::GetStarterRaces();
        if (!races.empty()) {
            unlockedRaces.insert(GetRaceID(races[0]));
        }
        Save();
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
    Save();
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
    Save();
    outStatus = "Unlocked " + WorldCatalog::BiomeToString(selected.type) + " biomes!";
    return true;
}

bool Store::IsRaceUnlocked(const RacePreset& race) const {
    return unlockedRaces.find(GetRaceID(race)) != unlockedRaces.end();
}

bool Store::IsBiomeUnlocked(BiomeType biome) const {
    return unlockedBiomes.find(GetBiomeID(biome)) != unlockedBiomes.end();
}

bool Store::Load() {
    std::ifstream in(saveFile);
    if (!in.is_open()) {
        return false;
    }

    unlockedRaces.clear();
    unlockedBiomes.clear();

    std::string tag;
    while (in >> tag) {
        if (tag == "BIOME") {
            int id = 0;
            if (in >> id) {
                unlockedBiomes.insert(id);
            }
        }
        else if (tag == "RACE") {
            std::string raceId;
            if (std::getline(in >> std::ws, raceId) && !raceId.empty()) {
                unlockedRaces.insert(raceId);
            }
        }
    }

    return !unlockedBiomes.empty() || !unlockedRaces.empty();
}

bool Store::Save() const {
    std::ofstream out(saveFile);
    if (!out.is_open()) {
        return false;
    }

    for (std::unordered_set<int>::const_iterator it = unlockedBiomes.begin(); it != unlockedBiomes.end(); ++it) {
        out << "BIOME " << *it << "\n";
    }
    for (std::unordered_set<std::string>::const_iterator it = unlockedRaces.begin(); it != unlockedRaces.end(); ++it) {
        out << "RACE " << *it << "\n";
    }

    return true;
}

std::string Store::GetRaceID(const RacePreset& race) const {
    return race.factionName + "_" + race.speciesName;
}

int Store::GetBiomeID(BiomeType biome) const {
    return static_cast<int>(biome);
}
