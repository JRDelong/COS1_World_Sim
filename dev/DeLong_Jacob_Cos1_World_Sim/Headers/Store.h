#pragma once

#include "Sim.h"
#include "WorldData.h"
#include <cstddef>
#include <string>
#include <unordered_set>

class Store {
public:
    Store();

    // Purchase AND immediately manifest/awaken into the active Sim world
    bool PurchaseRace(std::size_t index, Overseer& overseer, Sim& sim, std::string& outStatus);
    bool PurchaseBiome(std::size_t index, Overseer& overseer, Sim& sim, std::string& outStatus);

    // Unlock queries
    bool IsRaceUnlocked(const RacePreset& race) const;
    bool IsBiomeUnlocked(BiomeType biome) const;

private:
    std::unordered_set<std::string> unlockedRaces;
    std::unordered_set<int> unlockedBiomes;

    std::string GetRaceID(const RacePreset& race) const;
    int GetBiomeID(BiomeType biome) const;
};



