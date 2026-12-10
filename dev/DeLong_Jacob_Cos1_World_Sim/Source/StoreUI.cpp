#include "StoreUI.h"
#include "ConsoleUI.h"
#include "WorldData.h"
#include <cstddef>
#include <iostream>
#include <string>
#include <vector>


namespace {

    void HandleBiomeStore(Store& store, Overseer& overseer, Sim& sim) {
        std::string statusMsg;

        while (true) {
            ConsoleUI::ClearConsole();
            std::vector<BiomePreset> biomes = WorldCatalog::GetStarterBiomes();

            std::cout << "=================================================================\n";
            std::cout << "  OVERSEER STORE - MANIFEST BIOMES INTO THE WORLD\n";
            std::cout << "  Overseer Points: " << overseer.GetPoints() << " OP"
                << "  |  World Sectors: " << sim.GetSectors().size() << "\n";
            std::cout << "=================================================================\n\n";

            for (std::size_t i = 0; i < biomes.size(); ++i) {
                std::cout << "  [" << (i + 1) << "] " << biomes[i].name
                    << " (" << WorldCatalog::BiomeToString(biomes[i].type) << ") - "
                    << biomes[i].costOP << " OP\n"
                    << "      " << biomes[i].summary << "\n\n";
            }

            std::cout << "  [Q] Back to Store Menu\n";
            std::cout << "-----------------------------------------------------------------\n";
            if (!statusMsg.empty()) {
                std::cout << ">> " << statusMsg << "\n\n";
            }

            std::cout << "Enter biome number to manifest into the world: ";
            std::string input;
            if (!std::getline(std::cin, input) || input == "q" || input == "Q" || input.empty()) {
                return;
            }

            int choice = 0;
            if (ConsoleUI::TryParseChoice(input, 1, static_cast<int>(biomes.size()), choice)) {
                store.PurchaseBiome(static_cast<std::size_t>(choice - 1), overseer, sim, statusMsg);
            }
            else {
                statusMsg = "Invalid selection.";
            }
        }
    }

    void HandleRaceStore(Store& store, Overseer& overseer, Sim& sim) {
        std::string statusMsg;

        while (true) {
            ConsoleUI::ClearConsole();
            std::vector<RacePreset> races = WorldCatalog::GetStarterRaces();
            const std::vector<Sector>& sectors = sim.GetSectors();

            int openCount = 0;
            for (std::size_t i = 0; i < sectors.size(); ++i) {
                if (sectors[i].ownerAgentId == -1) {
                    ++openCount;
                }
            }

            std::cout << "=================================================================\n";
            std::cout << "  OVERSEER STORE - AWAKEN SENTIENT RACES INTO THE WORLD\n";
            std::cout << "  Overseer Points: " << overseer.GetPoints() << " OP"
                << "  |  Open Biomes: " << openCount << "\n";
            std::cout << "=================================================================\n\n";

            for (std::size_t i = 0; i < races.size(); ++i) {
                std::cout << "  [" << (i + 1) << "] " << races[i].factionName
                    << " (" << races[i].speciesName << ") - "
                    << races[i].costOP << " OP\n"
                    << "      Preferred Biome: " << WorldCatalog::BiomeToString(races[i].preferredBiome)
                    << " | Bonus: " << races[i].bonusSummary << "\n"
                    << "      " << races[i].summary << "\n\n";
            }

            std::cout << "  [Q] Back to Store Menu\n";
            std::cout << "-----------------------------------------------------------------\n";
            if (!statusMsg.empty()) {
                std::cout << ">> " << statusMsg << "\n\n";
            }

            std::cout << "Enter race number to awaken into the world: ";
            std::string input;
            if (!std::getline(std::cin, input) || input == "q" || input == "Q" || input.empty()) {
                return;
            }

            int choice = 0;
            if (ConsoleUI::TryParseChoice(input, 1, static_cast<int>(races.size()), choice)) {
                store.PurchaseRace(static_cast<std::size_t>(choice - 1), overseer, sim, statusMsg);
            }
            else {
                statusMsg = "Invalid selection.";
            }
        }
    }

}

namespace GenesisUI {

    void HandleStoreMenu(Store& store, Overseer& overseer, Sim& sim) {
        while (true) {
            ConsoleUI::ClearConsole();
            std::cout << "===============================================\n";
            std::cout << "  OVERSEER STORE (Manifest Into Active World)\n";
            std::cout << "  Overseer Points Available: " << overseer.GetPoints() << " OP\n";
            std::cout << "===============================================\n";
            std::cout << "  [1] Manifest a Biome\n";
            std::cout << "  [2] Awaken a Sentient Race\n";
            std::cout << "  [3] Return\n";
            std::cout << "-----------------------------------------------\n";
            std::cout << "Select an option: ";

            std::string choice;
            if (!std::getline(std::cin, choice) || choice == "3" || choice == "q" || choice == "Q") {
                return;
            }

            if (choice == "1") {
                HandleBiomeStore(store, overseer, sim);
            }
            else if (choice == "2") {
                HandleRaceStore(store, overseer, sim);
            }
        }
    }

    bool RunGenesisBiomes(Sim& sim, Overseer& overseer, Store& store) {
        std::vector<BiomePreset> catalog = WorldCatalog::GetStarterBiomes();
        std::string statusMsg;

        while (true) {
            ConsoleUI::ClearConsole();
            std::cout << "=================================================================\n";
            std::cout << "  WORLD GENESIS - STEP 1 OF 2: MANIFEST A BIOME\n";
            std::cout << "  Overseer Points: " << overseer.GetPoints() << " OP"
                << "  |  Biomes Created: " << sim.GetSectors().size() << "\n";
            std::cout << "=================================================================\n\n";
            std::cout << "  Manifest at least one unlocked biome before awakening life.\n\n";

            for (std::size_t i = 0; i < catalog.size(); ++i) {
                bool unlocked = store.IsBiomeUnlocked(catalog[i].type);
                std::cout << "  [" << (i + 1) << "] " << catalog[i].name
                    << " (" << WorldCatalog::BiomeToString(catalog[i].type) << ") - ";
                if (unlocked) {
                    std::cout << catalog[i].costOP << " OP\n";
                }
                else {
                    std::cout << "[LOCKED - Unlock in Store]\n";
                }
                std::cout << "      " << catalog[i].summary << "\n\n";
            }

            if (sim.HasAnySector()) {
                std::cout << "  [C] Continue to Step 2 (Awaken Sentient Race)\n";
            }
            std::cout << "  [S] Open Overseer Store\n";
            std::cout << "  [Q] Cancel & Return to Main Menu\n";
            std::cout << "-----------------------------------------------------------------\n";
            if (!statusMsg.empty()) {
                std::cout << ">> " << statusMsg << "\n\n";
            }

            std::cout << "Select an option: ";
            std::string input;
            if (!std::getline(std::cin, input) || input == "q" || input == "Q") {
                return false;
            }
            if (input == "s" || input == "S") {
                HandleStoreMenu(store, overseer, sim);
                statusMsg.clear();
                continue;
            }
            if ((input == "c" || input == "C") && sim.HasAnySector()) {
                return true;
            }

            int choice = 0;
            if (ConsoleUI::TryParseChoice(input, 1, static_cast<int>(catalog.size()), choice)) {
                const BiomePreset& selected = catalog[static_cast<std::size_t>(choice - 1)];
                if (!store.IsBiomeUnlocked(selected.type)) {
                    statusMsg = WorldCatalog::BiomeToString(selected.type) + " is locked! Press [S] to unlock it in the Store.";
                }
                else if (!overseer.SpendPoints(selected.costOP)) {
                    statusMsg = "Insufficient Overseer Points! Need " + std::to_string(selected.costOP) + " OP.";
                }
                else {
                    std::string sectorName = selected.name + " #" + std::to_string(sim.GetSectors().size() + 1);
                    sim.AddSector(sectorName, selected.type, selected.initialFood, selected.initialMaterials);
                    statusMsg = "Manifested " + sectorName + "! Buy another or press [C] to continue.";
                }
            }
            else {
                statusMsg = sim.HasAnySector()
                    ? "Enter a biome number, [C] to continue, [S] for Store, or [Q] to cancel."
                    : "You must manifest at least one unlocked biome first!";
            }
        }
    }

    bool RunGenesisRaces(Sim& sim, Overseer& overseer, Store& store) {
        std::vector<RacePreset> catalog = WorldCatalog::GetStarterRaces();
        std::string statusMsg;

        while (true) {
            ConsoleUI::ClearConsole();
            const std::vector<Sector>& sectors = sim.GetSectors();

            int openCount = 0;
            for (std::size_t i = 0; i < sectors.size(); ++i) {
                if (sectors[i].ownerAgentId == -1) {
                    ++openCount;
                }
            }

            std::cout << "=================================================================\n";
            std::cout << "  WORLD GENESIS - STEP 2 OF 2: AWAKEN A SENTIENT RACE\n";
            std::cout << "  Overseer Points: " << overseer.GetPoints() << " OP"
                << "  |  Races: " << sim.GetAgents().size()
                << "  |  Open Biomes: " << openCount << "\n";
            std::cout << "=================================================================\n\n";
            std::cout << "  Awaken at least one unlocked sentient race to begin watching.\n\n";
            for (std::size_t i = 0; i < catalog.size(); ++i) {
                bool unlocked = store.IsRaceUnlocked(catalog[i]);
                std::cout << "  [" << (i + 1) << "] " << catalog[i].factionName
                    << " (" << catalog[i].speciesName << ") - ";
                if (unlocked) {
                    std::cout << catalog[i].costOP << " OP\n";
                }
                else {
                    std::cout << "[LOCKED - Unlock in Store]\n";
                }
                std::cout << "      Preferred Biome: " << WorldCatalog::BiomeToString(catalog[i].preferredBiome)
                    << " | Bonus: " << catalog[i].bonusSummary << "\n"
                    << "      " << catalog[i].summary << "\n\n";
            }
            if (sim.HasAnyAgent()) {
                std::cout << "  [B] Begin World Observation\n";
            }
            std::cout << "  [S] Open Overseer Store\n";
            std::cout << "  [Q] Cancel & Return to Main Menu\n";
            std::cout << "-----------------------------------------------------------------\n";
            if (!statusMsg.empty()) {
                std::cout << ">> " << statusMsg << "\n\n";
            }
            std::cout << "Select an option: ";
            std::string input;
            if (!std::getline(std::cin, input) || input == "q" || input == "Q") {
                return false;
            }
            if (input == "s" || input == "S") {
                HandleStoreMenu(store, overseer, sim);
                statusMsg.clear();
                continue;
            }
            if ((input == "b" || input == "B") && sim.HasAnyAgent()) {
                return true;
            }
            int choice = 0;
            if (ConsoleUI::TryParseChoice(input, 1, static_cast<int>(catalog.size()), choice)) {
                const RacePreset& selected = catalog[static_cast<std::size_t>(choice - 1)];
                if (!store.IsRaceUnlocked(selected)) {
                    statusMsg = selected.factionName + " is locked! Press [S] to unlock them in the Store.";
                    continue;
                }
                if (openCount == 0) {
                    statusMsg = "No unclaimed biomes left! Press [B] to begin observation.";
                    continue;
                }
                if (overseer.GetPoints() < selected.costOP) {
                    statusMsg = "Insufficient Overseer Points! Need " + std::to_string(selected.costOP) + " OP.";
                    continue;
                }
                int chosenSectorId = -1;
                for (std::size_t i = 0; i < sectors.size(); ++i) {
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
                if (chosenSectorId != -1 && overseer.SpendPoints(selected.costOP)) {
                    sim.AddAgent(selected.factionName,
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
                        &overseer);
                    statusMsg = "Awakened " + selected.factionName + " in " +
                        sectors[static_cast<std::size_t>(chosenSectorId)].name + "!";
                }
            }
            else {
                statusMsg = sim.HasAnyAgent()
                    ? "Enter a race number, [B] to begin, [S] for Store, or [Q] to cancel."
                    : "You must awaken at least one unlocked race before starting!";
            }
        }
    }
}
