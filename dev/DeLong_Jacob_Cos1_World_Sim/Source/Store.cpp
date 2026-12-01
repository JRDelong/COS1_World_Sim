#include "Store.h"

Store::Store() {
    // Starter unlocks for a new session
    unlockedBiomes.insert(GetBiomeID(BiomeType::Forest));

    std::vector<RacePreset> races = WorldCatalog::GetStarterRaces();
    if (!races.empty()) {
        unlockedRaces.insert(GetRaceID(races[0]));
    }
}

bool Store::PurchaseRace(std::size_t index, Overseer& overseer, Sim& sim, std::string& outStatus) {
    std::vector<RacePreset> races = WorldCatalog::GetStarterRaces();
    if (index >= races.size()) {
        outStatus = "Invalid race selection.";
        return false;
    }

    const RacePreset& selected = races[index];
    const std::vector<Sector>& sectors = sim.GetSectors();

    // Find an unclaimed sector, preferring the race's preferred biome
    int chosenSectorId = -1;
    for (size_t i = 0; i < sectors.size(); ++i) {
        if (sectors[i].ownerAgentId == -1) {
            if (chosenSectorId == -1) {
                chosenSectorId = sectors[i].id;
            }
            if (sectors[i].biome == selected.preferredBiome) {
                chosenSectorId = sectors[i].id;
                break;
            }
        }
    }

    if (chosenSectorId == -1) {
        outStatus = "No unclaimed biomes available! Manifest a biome in the Store first.";
        return false;
    }

    if (!overseer.SpendPoints(selected.costOP)) {
        outStatus = "Not enough Overseer Points! Need " + std::to_string(selected.costOP) + " OP.";
        return false;
    }

    unlockedRaces.insert(GetRaceID(selected));
    sim.AddAgent(
        selected.factionName,
        selected.speciesName,
        selected.preferredBiome,
        chosenSectorId,
        selected.startingAggression,
        selected.startingAdaptability,
        selected.foodBonus,
        selected.materialBonus,
        selected.tradeBonus,
        selected.combatBonus,
        selected.bonusSummary,
        &overseer
    );

    outStatus = "Awakened " + selected.factionName + " (" + selected.speciesName + ") in " +
        sectors[static_cast<std::size_t>(chosenSectorId)].name + "!";
    return true;
}

bool Store::PurchaseBiome(std::size_t index, Overseer& overseer, Sim& sim, std::string& outStatus) {
    std::vector<BiomePreset> biomes = WorldCatalog::GetStarterBiomes();
    if (index >= biomes.size()) {
        outStatus = "Invalid biome selection.";
        return false;
    }

    const BiomePreset& selected = biomes[index];

    if (!overseer.SpendPoints(selected.costOP)) {
        outStatus = "Not enough Overseer Points! Need " + std::to_string(selected.costOP) + " OP.";
        return false;
    }

    unlockedBiomes.insert(GetBiomeID(selected.type));
    std::string sectorName = selected.name + " #" + std::to_string(sim.GetSectors().size() + 1);
    sim.AddSector(sectorName, selected.type, selected.initialFood, selected.initialMaterials);

    outStatus = "Manifested " + sectorName + " (" + WorldCatalog::BiomeToString(selected.type) + ") into the world!";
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

