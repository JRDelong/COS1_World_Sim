#pragma once

#include "WorldData.h"

#include <cstddef>
#include <string>
#include <unordered_set>

class Store {
public:
    explicit Store(const std::string& saveFile = "store_unlocks.txt");


    void Show(Player& overseer);


    bool PurchaseRace(std::size_t index, Player& overseer);
    bool PurchaseBiome(std::size_t index, Player& overseer);


    bool IsRaceUnlocked(const RacePreset& race) const;
    bool IsBiomeUnlocked(BiomeType biome) const;


    bool Load();
    bool Save() const;

private:
    std::string saveFile;

    std::unordered_set<std::string> unlockedRaces;
    std::unordered_set<int> unlockedBiomes;

    std::string GetRaceID(const RacePreset& race) const;
    int GetBiomeID(BiomeType biome) const;

    void ShowMainMenu(Player& overseer);
    void ShowRaceStore(Player& overseer);
    void ShowBiomeStore(Player& overseer);

    void DisplayRaceCatalog(const Player& overseer) const;
    void DisplayBiomeCatalog(const Player& overseer) const;

    void ClearConsole() const;
    void Pause() const;
};
