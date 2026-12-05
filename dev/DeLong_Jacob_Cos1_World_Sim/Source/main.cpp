#define NOMINMAX
#include <windows.h>

#include "MainMenu.h"
#include "Sim.h"
#include "Store.h"
#include "WorldData.h"
#include <algorithm>
#include <chrono>
#include <conio.h>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

namespace {

    void ClearConsole() {
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        DWORD written = 0;

        if (GetConsoleScreenBufferInfo(hOut, &csbi)) {
            DWORD cellCount = static_cast<DWORD>(csbi.dwSize.X) * static_cast<DWORD>(csbi.dwSize.Y);
            COORD home = { 0, 0 };
            FillConsoleOutputCharacterA(hOut, ' ', cellCount, home, &written);
            FillConsoleOutputAttribute(hOut, csbi.wAttributes, cellCount, home, &written);
            SetConsoleCursorPosition(hOut, home);
        }
    }

    void MoveCursorWindowTop() {
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        if (GetConsoleScreenBufferInfo(hOut, &csbi)) {
            COORD topLeft = { csbi.srWindow.Left, csbi.srWindow.Top };
            SetConsoleCursorPosition(hOut, topLeft);
        }
    }

    void SetCursorVisible(bool visible) {
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_CURSOR_INFO cursorInfo;
        if (GetConsoleCursorInfo(hOut, &cursorInfo)) {
            cursorInfo.bVisible = visible ? TRUE : FALSE;
            SetConsoleCursorInfo(hOut, &cursorInfo);
        }
    }

    int GetVisibleConsoleWidth() {
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        if (GetConsoleScreenBufferInfo(hOut, &csbi)) {
            int width = csbi.srWindow.Right - csbi.srWindow.Left + 1;
            if (width > 20) {
                return width - 1;
            }
        }
        return 119;
    }

    int GetVisibleConsoleHeight() {
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        if (GetConsoleScreenBufferInfo(hOut, &csbi)) {
            int height = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
            if (height > 10) {
                return height;
            }
        }
        return 30;
    }

    void AppendWrappedPaddedLine(std::vector<std::string>& lines,
        const std::string& text,
        int width,
        const std::string& wrapIndent = "      ") {
        if (text.empty()) {
            lines.push_back(std::string(static_cast<std::size_t>(width), ' '));
            return;
        }

        std::size_t pos = 0;
        bool firstLine = true;
        while (pos < text.size()) {
            std::string prefix = firstLine ? "" : wrapIndent;
            int avail = width - static_cast<int>(prefix.size());
            if (avail <= 10) {
                avail = width;
                prefix.clear();
            }

            std::size_t take = std::min<std::size_t>(static_cast<std::size_t>(avail), text.size() - pos);
            if (pos + take < text.size()) {
                std::size_t lastSpace = text.rfind(' ', pos + take);
                if (lastSpace != std::string::npos && lastSpace > pos) {
                    take = lastSpace - pos;
                }
            }

            std::string row = prefix + text.substr(pos, take);
            if (static_cast<int>(row.size()) < width) {
                row.append(static_cast<std::size_t>(width - static_cast<int>(row.size())), ' ');
            }
            lines.push_back(row);

            pos += take;
            while (pos < text.size() && text[pos] == ' ') {
                ++pos;
            }
            firstLine = false;
        }
    }

    void PauseForEnter(const std::string& prompt = "Press Enter to return...") {
        std::cout << "\n" << prompt;
        std::string dummy;
        std::getline(std::cin, dummy);
    }

    void PrintBoxMenu(const std::string& title, const std::string& subtitle, const std::vector<std::string>& options) {
        ClearConsole();
        std::cout << "===============================================\n";
        std::cout << "  " << title << "\n";
        if (!subtitle.empty()) {
            std::cout << "  " << subtitle << "\n";
        }
        std::cout << "===============================================\n";
        for (size_t i = 0; i < options.size(); ++i) {
            std::cout << "  [" << (i + 1) << "] " << options[i] << "\n";
        }
        std::cout << "-----------------------------------------------\n";
        std::cout << "Select an option: ";
    }

    void HandleBiomeStore(Store& store, Overseer& overseer, Sim& sim) {
        std::string statusMsg;

        while (true) {
            ClearConsole();
            std::vector<BiomePreset> biomes = WorldCatalog::GetStarterBiomes();

            std::cout << "=================================================================\n";
            std::cout << "  OVERSEER STORE - MANIFEST BIOMES INTO THE WORLD\n";
            std::cout << "  Overseer Points: " << overseer.GetPoints() << " OP"
                << "  |  World Sectors: " << sim.GetSectors().size() << "\n";
            std::cout << "=================================================================\n\n";

            for (size_t i = 0; i < biomes.size(); ++i) {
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

            char* endPtr = nullptr;
            long choice = std::strtol(input.c_str(), &endPtr, 10);
            if (endPtr != input.c_str() && *endPtr == '\0' && choice >= 1 && choice <= static_cast<long>(biomes.size())) {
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
            ClearConsole();
            std::vector<RacePreset> races = WorldCatalog::GetStarterRaces();
            const std::vector<Sector>& sectors = sim.GetSectors();

            int openCount = 0;
            for (size_t i = 0; i < sectors.size(); ++i) {
                if (sectors[i].ownerAgentId == -1) {
                    ++openCount;
                }
            }

            std::cout << "=================================================================\n";
            std::cout << "  OVERSEER STORE - AWAKEN SENTIENT RACES INTO THE WORLD\n";
            std::cout << "  Overseer Points: " << overseer.GetPoints() << " OP"
                << "  |  Open Biomes: " << openCount << "\n";
            std::cout << "=================================================================\n\n";

            for (size_t i = 0; i < races.size(); ++i) {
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

            char* endPtr = nullptr;
            long choice = std::strtol(input.c_str(), &endPtr, 10);
            if (endPtr != input.c_str() && *endPtr == '\0' && choice >= 1 && choice <= static_cast<long>(races.size())) {
                store.PurchaseRace(static_cast<std::size_t>(choice - 1), overseer, sim, statusMsg);
            }
            else {
                statusMsg = "Invalid selection.";
            }
        }
    }

    void HandleStoreMenu(Store& store, Overseer& overseer, Sim& sim) {
        while (true) {
            ClearConsole();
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
            ClearConsole();
            std::cout << "=================================================================\n";
            std::cout << "  WORLD GENESIS - STEP 1 OF 2: MANIFEST A BIOME\n";
            std::cout << "  Overseer Points: " << overseer.GetPoints() << " OP"
                << "  |  Biomes Created: " << sim.GetSectors().size() << "\n";
            std::cout << "=================================================================\n\n";
            std::cout << "  Manifest at least one unlocked biome before awakening life.\n\n";

            for (size_t i = 0; i < catalog.size(); ++i) {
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
            char* endPtr = nullptr;
            long choice = std::strtol(input.c_str(), &endPtr, 10);
            if (endPtr != input.c_str() && *endPtr == '\0' && choice >= 1 && choice <= static_cast<long>(catalog.size())) {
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
            ClearConsole();
            const std::vector<Sector>& sectors = sim.GetSectors();

            int openCount = 0;
            for (size_t i = 0; i < sectors.size(); ++i) {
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

            for (size_t i = 0; i < catalog.size(); ++i) {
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

            char* endPtr = nullptr;
            long choice = std::strtol(input.c_str(), &endPtr, 10);
            if (endPtr != input.c_str() && *endPtr == '\0' && choice >= 1 && choice <= static_cast<long>(catalog.size())) {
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

    void RenderAchievementsScreen(const Sim& sim, const Overseer& overseer) {
        ClearConsole();
        const AchievementTracker& ach = sim.GetAchievements();
        std::cout << "=================================================================\n";
        std::cout << "  WORLD OVERSEER - ACHIEVEMENTS ("
            << ach.GetUnlockedCount() << " / " << ach.GetTotalCount() << ")\n";
        std::cout << "  Overseer Points Available: " << overseer.GetPoints() << " OP\n";
        std::cout << "=================================================================\n\n";
        const std::vector<AchievementItem>& items = ach.GetAll();
        for (size_t i = 0; i < items.size(); ++i) {
            std::cout << (items[i].unlocked ? "[UNLOCKED] " : "[LOCKED]   ")
                << items[i].title << " (+" << items[i].rewardPoints << " OP)\n"
                << "           " << items[i].description << "\n\n";
        }
        PauseForEnter("Press Enter to return to the Observer View...");
    }
    void HandleDivineGuidanceInput(Sim& sim) {
        ClearConsole();
        const std::vector<Agent>& agents = sim.GetAgents();
        std::cout << "=================================================================\n";
        std::cout << "  WORLD OVERSEER - DIVINE GUIDANCE (Indirect Whisper)\n";
        std::cout << "=================================================================\n";
        std::cout << "  Whisper a suggested action to a civilization. They may heed\n";
        std::cout << "  your guidance or ignore it based on hunger, pride, and nature.\n\n";
        std::cout << "  [ACTIVE CIVILIZATIONS]\n";
        for (size_t i = 0; i < agents.size(); ++i) {
            if (agents[i].population > 0) {
                std::cout << "    [" << agents[i].id << "] " << agents[i].name
                    << " (" << agents[i].species << " | Aggr: " << agents[i].aggression
                    << " | Pop: " << agents[i].population << ")\n";
            }
        }
        std::cout << "\n  Enter Civilization ID (or [Q] to cancel): ";
        std::string idInput;
        if (!std::getline(std::cin, idInput) || idInput == "q" || idInput == "Q" || idInput.empty()) {
            return;
        }
        char* endPtr = nullptr;
        long chosenId = std::strtol(idInput.c_str(), &endPtr, 10);
        if (endPtr == idInput.c_str() || *endPtr != '\0' ||
            chosenId < 0 || chosenId >= static_cast<int>(agents.size()) ||
            agents[static_cast<std::size_t>(chosenId)].population <= 0) {
            PauseForEnter("Invalid civilization ID. Press Enter to return...");
            return;
        }
        std::cout << "\n  Choose a suggested goal for " << agents[static_cast<std::size_t>(chosenId)].name << ":\n";
        std::cout << "    [1] Farm (Cultivate crops)\n";
        std::cout << "    [2] Forage (Gather wild food)\n";
        std::cout << "    [3] Expand (Claim open land)\n";
        std::cout << "    [4] Trade (Exchange goods with neighbors)\n";
        std::cout << "    [5] Fortify (Stockpile materials)\n";
        std::cout << "    [6] Raid (Attack a rival sector)\n";
        std::cout << "  Select goal (1-6): ";
        std::string goalInput;
        if (!std::getline(std::cin, goalInput)) {
            return;
        }
        AgentGoal chosenGoal = AgentGoal::Farm;
        if (goalInput == "1") chosenGoal = AgentGoal::Farm;
        else if (goalInput == "2") chosenGoal = AgentGoal::Forage;
        else if (goalInput == "3") chosenGoal = AgentGoal::Expand;
        else if (goalInput == "4") chosenGoal = AgentGoal::Trade;
        else if (goalInput == "5") chosenGoal = AgentGoal::Fortify;
        else if (goalInput == "6") chosenGoal = AgentGoal::Raid;
        else {
            PauseForEnter("Invalid goal selection. Press Enter to return...");
            return;
        }
        sim.SuggestAgentGoal(static_cast<int>(chosenId), chosenGoal);
        PauseForEnter("Whisper sent! Resume or advance a tick to see their reaction...");
    }
    void RenderObserverHUD(const Sim& sim,
        const Overseer& overseer,
        const GameSettings& settings,
        bool paused,
        int speedMultiplier) {
        const int width = GetVisibleConsoleWidth();
        const int maxRows = GetVisibleConsoleHeight() - 1;
        const AchievementTracker& ach = sim.GetAchievements();
        std::vector<std::string> lines;
        lines.reserve(static_cast<std::size_t>(maxRows));
        AppendWrappedPaddedLine(lines, "=================================================================", width);
        AppendWrappedPaddedLine(lines, "  WORLD OVERSEER - OBSERVER CONSOLE", width);
        AppendWrappedPaddedLine(lines,
            "  Tick: " + std::to_string(sim.GetCurrentTick()) +
            "  |  Overseer Points: " + std::to_string(overseer.GetPoints()) + " OP" +
            "  |  Achievements: " + std::to_string(ach.GetUnlockedCount()) + "/" + std::to_string(ach.GetTotalCount()),
            width);
        AppendWrappedPaddedLine(lines, "=================================================================", width);
        const std::vector<WorldModifier>& mods = sim.GetActiveModifiers();
        AppendWrappedPaddedLine(lines, "[ACTIVE WORLD LAWS & PHENOMENA]", width);
        if (mods.empty()) {
            AppendWrappedPaddedLine(lines, "  None enacted yet.", width);
        }
        else {
            for (size_t i = 0; i < mods.size(); ++i) {
                std::string modLine = "  - " + mods[i].name;
                if (!mods[i].isPermanent) {
                    modLine += " (" + std::to_string(mods[i].remainingTicks) + " ticks left)";
                }
                else {
                    modLine += " (Permanent Law)";
                }
                AppendWrappedPaddedLine(lines, modLine, width);
            }
        }
        const std::vector<Sector>& sectors = sim.GetSectors();
        const std::vector<Agent>& agents = sim.GetAgents();
        AppendWrappedPaddedLine(lines, "[WORLD SECTORS]", width);
        for (size_t i = 0; i < sectors.size(); ++i) {
            std::string ownerName = "Unclaimed";
            if (sectors[i].ownerAgentId >= 0 && sectors[i].ownerAgentId < static_cast<int>(agents.size())) {
                ownerName = agents[static_cast<std::size_t>(sectors[i].ownerAgentId)].name;
            }
            AppendWrappedPaddedLine(lines,
                "  #" + std::to_string(sectors[i].id) + " " + sectors[i].name +
                " (" + WorldCatalog::BiomeToString(sectors[i].biome) + ")" +
                " | Owner: " + ownerName +
                " | Food: " + std::to_string(sectors[i].foodSupply) +
                " | Mat: " + std::to_string(sectors[i].materialSupply),
                width);
        }
        AppendWrappedPaddedLine(lines, "[CIVILIZATIONS]", width);
        for (size_t i = 0; i < agents.size(); ++i) {
            if (agents[i].population <= 0) {
                AppendWrappedPaddedLine(lines,
                    "  * " + agents[i].name + " (" + agents[i].species + ") - EXTINCT",
                    width);
                continue;
            }

            std::string regionName = "Unknown";
            if (agents[i].homeSectorId >= 0 && agents[i].homeSectorId < static_cast<int>(sectors.size())) {
                regionName = sectors[static_cast<std::size_t>(agents[i].homeSectorId)].name;
            }

            std::string civLine =
                "  * [" + std::to_string(agents[i].id) + "] " + agents[i].name +
                " (" + agents[i].species + " | Pref: " + WorldCatalog::BiomeToString(agents[i].preferredBiome) + ")" +
                " | Pop: " + std::to_string(agents[i].population) +
                " | Food: " + std::to_string(agents[i].food) +
                " | Mat: " + std::to_string(agents[i].materials) +
                " | Aggr: " + std::to_string(agents[i].aggression) +
                " | Region: " + regionName;

            if (!agents[i].bonusSummary.empty()) {
                civLine += " | Perk: " + agents[i].bonusSummary;
            }
            if (agents[i].hasGuidance) {
                civLine += " [Whisper: " + Sim::GoalToString(agents[i].suggestedGoal) + "]";
            }

            // Gather Allies (rel >= 35) and Rivals (rel <= -25)
            std::string allies;
            std::string rivals;
            for (size_t j = 0; j < agents.size(); ++j) {
                if (i == j || agents[j].population <= 0) {
                    continue;
                }
                int rel = sim.GetRelation(agents[i], agents[j].id);
                if (rel >= 35) {
                    if (!allies.empty()) allies += ", ";
                    allies += agents[j].name;
                }
                else if (rel <= -25) {
                    if (!rivals.empty()) rivals += ", ";
                    rivals += agents[j].name;
                }
            }

            if (!allies.empty()) {
                civLine += " | Allies: " + allies;
            }
            if (!rivals.empty()) {
                civLine += " | Rivals: " + rivals;
            }

            AppendWrappedPaddedLine(lines, civLine, width);
        }

        std::vector<std::string> footer;
        AppendWrappedPaddedLine(footer, "-----------------------------------------------------------------", width);
        AppendWrappedPaddedLine(footer,
            std::string("  Simulation: ") + (paused ? "PAUSED" : "RUNNING") +
            " | Speed: " + std::to_string(speedMultiplier) + "x" +
            "  |  [P] Pause  [1/2/5] Speed  [Enter] +1  [F] +" + std::to_string(settings.fastForwardStep),
            width);
        AppendWrappedPaddedLine(footer,
            "  [G] Guidance  |  [S] Store  |  [A] Achievements  |  [Q] Quit",
            width);
        AppendWrappedPaddedLine(footer, "-----------------------------------------------------------------", width);
        AppendWrappedPaddedLine(lines, "[WORLD CHRONICLE - RECENT EVENTS]", width);
        int chronicleBudget = maxRows - static_cast<int>(lines.size()) - static_cast<int>(footer.size());
        if (chronicleBudget < 2) {
            chronicleBudget = 2;
        }
        std::vector recent = sim.GetRecentEvents(settings.defaultEventLogCount);
        std::vector<std::string> chronicleLines;
        if (recent.empty()) {
            AppendWrappedPaddedLine(chronicleLines, "  The world awaits its first spark...", width);
        }
        else {
            for (size_t i = 0; i < recent.size(); ++i) {
                AppendWrappedPaddedLine(chronicleLines,
                    "  [T" + std::to_string(recent[i].tick) + "] " +
                    Sim::CategoryTag(recent[i].category) +
                    recent[i].message,
                    width);
            }
        }
        int startChronicle = 0;
        if (static_cast<int>(chronicleLines.size()) > chronicleBudget) {
            startChronicle = static_cast<int>(chronicleLines.size()) - chronicleBudget;
        }
        for (int i = startChronicle; i < static_cast<int>(chronicleLines.size()); ++i) {
            lines.push_back(chronicleLines[static_cast<std::size_t>(i)]);
        }
        while (static_cast<int>(lines.size() + footer.size()) < maxRows) {
            lines.push_back(std::string(static_cast<std::size_t>(width), ' '));
        }
        for (size_t i = 0; i < footer.size(); ++i) {
            lines.push_back(footer[i]);
        }
        std::string frame;
        frame.reserve(static_cast<std::size_t>(maxRows * (width + 1)));
        for (int i = 0; i < maxRows && i < static_cast<int>(lines.size()); ++i) {
            frame += lines[static_cast<std::size_t>(i)];
            if (i + 1 < maxRows) {
                frame += '\n';
            }
        }
        MoveCursorWindowTop();
        std::cout << frame;
        std::cout.flush();
    }
    void RunObserverSession(Sim& sim, Overseer& overseer, Store& store, const GameSettings& settings) {
        using clock = std::chrono::steady_clock;
        sim.EvaluateMilestones(&overseer);
        bool running = true;
        bool paused = false;
        bool needsRedraw = true;
        int speedMultiplier = 1;
        constexpr double secondsPerTick = 10.0;
        auto previousFrame = clock::now();
        std::chrono::duration<double> accumulator(0.0);
        ClearConsole();
        SetCursorVisible(false);
        while (running) {
            auto now = clock::now();
            std::chrono::duration<double> elapsed = now - previousFrame;
            previousFrame = now;
            const double elapsedSeconds = std::min<double>(elapsed.count(), 0.25);
            while (_kbhit()) {
                int key = _getch();
                if (key == 0 || key == 224) {
                    _getch();
                    continue;
                }
                char command = static_cast<char>(key);
                switch (command) {
                case 'q':
                case 'Q':
                    running = false;
                    break;
                case 'p':
                case 'P':
                    paused = !paused;
                    accumulator = std::chrono::duration<double>(0.0);
                    needsRedraw = true;
                    break;
                case '1':
                    speedMultiplier = 1;
                    needsRedraw = true;
                    break;
                case '2':
                    speedMultiplier = 2;
                    needsRedraw = true;
                    break;
                case '5':
                    speedMultiplier = 5;
                    needsRedraw = true;
                    break;
                case 'f':
                case 'F':
                    sim.AdvanceTicks(settings.fastForwardStep, &overseer);
                    accumulator = std::chrono::duration<double>(0.0);
                    needsRedraw = true;
                    break;
                case '\r':
                case '\n':
                    sim.StepSingleTick(&overseer);
                    accumulator = std::chrono::duration<double>(0.0);
                    needsRedraw = true;
                    break;
                case 'g':
                case 'G':
                    paused = true;
                    SetCursorVisible(true);
                    HandleDivineGuidanceInput(sim);
                    SetCursorVisible(false);
                    ClearConsole();
                    accumulator = std::chrono::duration<double>(0.0);
                    previousFrame = clock::now();
                    needsRedraw = true;
                    break;
                case 's':
                case 'S':
                    paused = true;
                    SetCursorVisible(true);
                    HandleStoreMenu(store, overseer, sim);
                    SetCursorVisible(false);
                    ClearConsole();
                    accumulator = std::chrono::duration<double>(0.0);
                    previousFrame = clock::now();
                    needsRedraw = true;
                    break;
                case 'a':
                case 'A':
                    paused = true;
                    SetCursorVisible(true);
                    RenderAchievementsScreen(sim, overseer);
                    SetCursorVisible(false);
                    ClearConsole();
                    accumulator = std::chrono::duration<double>(0.0);
                    previousFrame = clock::now();
                    needsRedraw = true;
                    break;
                }
            }
            if (!running) {
                break;
            }
            if (!paused) {
                accumulator += std::chrono::duration<double>(elapsedSeconds * speedMultiplier);
                int ticksThisFrame = 0;
                constexpr int maxTicksPerFrame = 5;
                while (accumulator.count() >= secondsPerTick && ticksThisFrame < maxTicksPerFrame) {
                    sim.StepSingleTick(&overseer);
                    accumulator -= std::chrono::duration<double>(secondsPerTick);
                    ++ticksThisFrame;
                    needsRedraw = true;
                }
            }
            if (needsRedraw) {
                RenderObserverHUD(sim, overseer, settings, paused, speedMultiplier);
                needsRedraw = false;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(15));
        }
        SetCursorVisible(true);
    }

    void HandleSingleplayerMenu(const GameSettings& settings) {
        while (true) {
            PrintBoxMenu("SINGLEPLAYER", "", MainMenu::GetSingleplayerOptions());
            std::string choice;
            if (!std::getline(std::cin, choice)) {
                return;
            }
            if (choice == "1") {
                Overseer overseer(1000);
                Store store;
                Sim sim;

                if (RunGenesisBiomes(sim, overseer, store) && RunGenesisRaces(sim, overseer, store)) {
                    RunObserverSession(sim, overseer, store, settings);
                }
            }

            else if (choice == "2") {
                ClearConsole();
                std::cout << "===============================================\n";
                std::cout << "  LOAD SAVED WORLD\n";
                std::cout << "===============================================\n";
                std::cout << "  [Placeholder] Save/Load system coming soon.\n";
                PauseForEnter();
            }
            else if (choice == "3" || choice == "q" || choice == "Q") {
                return;
            }
        }
    }
    void HandleMultiplayerMenu() {
        while (true) {
            PrintBoxMenu("MULTIPLAYER", "", MainMenu::GetMultiplayerOptions());
            std::string choice;
            if (!std::getline(std::cin, choice)) {
                return;
            }
            if (choice == "1" || choice == "2" || choice == "3") {
                ClearConsole();
                std::cout << "===============================================\n";
                std::cout << "  MULTIPLAYER PLACEHOLDER\n";
                std::cout << "===============================================\n";
                std::cout << "  [Placeholder] Shared Pantheon worlds coming soon.\n";
                PauseForEnter();
            }
            else if (choice == "4" || choice == "q" || choice == "Q") {
                return;
            }
        }
    }
    void HandleOptionsMenu(GameSettings& settings) {
        while (true) {
            PrintBoxMenu("OPTIONS", "", MainMenu::GetOptionsList(settings));
            std::string choice;
            if (!std::getline(std::cin, choice)) {
                return;
            }
            if (choice == "1") {
                MainMenu::CycleLogCount(settings);
            }
            else if (choice == "2") {
                MainMenu::CycleFastForwardStep(settings);
            }
            else if (choice == "3") {
                settings = GameSettings();
            }
            else if (choice == "4" || choice == "q" || choice == "Q") {
                return;
            }
        }
    }
}
int main() {
    GameSettings settings;
    while (true) {
        PrintBoxMenu(MainMenu::GetTitle(), MainMenu::GetSubtitle(), MainMenu::GetMainOptions());
        std::string choice;
        if (!std::getline(std::cin, choice)) {
            break;
        }
        if (choice == "1") {
            HandleSingleplayerMenu(settings);
        }
        else if (choice == "2") {
            HandleMultiplayerMenu();
        }
        else if (choice == "3") {
            HandleOptionsMenu(settings);
        }
        else if (choice == "4" || choice == "q" || choice == "Q") {
            break;
        }
    }
    return 0;
}









