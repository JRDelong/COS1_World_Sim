#include "MainMenu.h"
#include "Sim.h"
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
        std::system("cls");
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

    bool RunGenesisBiomes(Sim& sim, Overseer& overseer) {
        std::vector<BiomePreset> catalog = WorldCatalog::GetStarterBiomes();
        std::string statusMsg;

        while (true) {
            ClearConsole();
            std::cout << "=================================================================\n";
            std::cout << "  WORLD GENESIS - STEP 1 OF 2: MANIFEST A BIOME\n";
            std::cout << "  Overseer Points: " << overseer.GetPoints() << " OP"
                << "  |  Biomes Created: " << sim.GetSectors().size() << "\n";
            std::cout << "=================================================================\n\n";
            std::cout << "  The world begins empty. Manifest at least one biome first.\n\n";

            for (size_t i = 0; i < catalog.size(); ++i) {
                std::cout << "  [" << (i + 1) << "] " << catalog[i].name
                    << " (" << WorldCatalog::BiomeToString(catalog[i].type) << ") - "
                    << catalog[i].costOP << " OP\n"
                    << "      " << catalog[i].summary << "\n\n";
            }

            if (sim.HasAnySector()) {
                std::cout << "  [C] Continue to Step 2 (Awaken Sentient Race)\n";
            }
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
            if ((input == "c" || input == "C") && sim.HasAnySector()) {
                return true;
            }

            char* endPtr = nullptr;
            long choice = std::strtol(input.c_str(), &endPtr, 10);
            if (endPtr != input.c_str() && *endPtr == '\0' && choice >= 1 && choice <= static_cast<long>(catalog.size())) {
                const BiomePreset& selected = catalog[choice - 1];
                if (!overseer.SpendPoints(selected.costOP)) {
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
                    ? "Enter a biome number, [C] to continue, or [Q] to cancel."
                    : "You must buy at least one biome first!";
            }
        }
    }

    bool RunGenesisRaces(Sim& sim, Overseer& overseer) {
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
            std::cout << "  Awaken at least one sentient race to begin watching the world.\n\n";

            for (size_t i = 0; i < catalog.size(); ++i) {
                std::cout << "  [" << (i + 1) << "] " << catalog[i].factionName
                    << " (" << catalog[i].speciesName << " | Prefers: "
                    << WorldCatalog::BiomeToString(catalog[i].preferredBiome) << ") - "
                    << catalog[i].costOP << " OP\n"
                    << "      " << catalog[i].summary << "\n\n";
            }

            if (sim.HasAnyAgent()) {
                std::cout << "  [S] Start World Observation\n";
            }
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
            if ((input == "s" || input == "S") && sim.HasAnyAgent()) {
                return true;
            }

            char* endPtr = nullptr;
            long choice = std::strtol(input.c_str(), &endPtr, 10);
            if (endPtr != input.c_str() && *endPtr == '\0' && choice >= 1 && choice <= static_cast<long>(catalog.size())) {
                if (openCount == 0) {
                    statusMsg = "No unclaimed biomes left! Press [S] to begin observation.";
                    continue;
                }

                const RacePreset& selected = catalog[choice - 1];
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
                        &overseer);
                    statusMsg = "Awakened " + selected.factionName + " in " + sectors[chosenSectorId].name + "!";
                }
            }
            else {
                statusMsg = sim.HasAnyAgent()
                    ? "Enter a race number, [S] to start observation, or [Q] to cancel."
                    : "You must awaken at least one race before starting!";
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
            chosenId < 0 || chosenId >= static_cast<long>(agents.size()) ||
            agents[chosenId].population <= 0) {
            PauseForEnter("Invalid civilization ID. Press Enter to return...");
            return;
        }
        std::cout << "\n  Choose a suggested goal for " << agents[chosenId].name << ":\n";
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
        ClearConsole();
        const AchievementTracker& ach = sim.GetAchievements();
        std::cout << "=================================================================\n";
        std::cout << "  WORLD OVERSEER - OBSERVER CONSOLE\n";
        std::cout << "  Tick: " << sim.GetCurrentTick()
            << "  |  Overseer Points: " << overseer.GetPoints() << " OP"
            << "  |  Achievements: " << ach.GetUnlockedCount() << "/" << ach.GetTotalCount() << "\n";
        std::cout << "=================================================================\n";
        const std::vector<WorldModifier>& mods = sim.GetActiveModifiers();
        std::cout << "\n[ACTIVE WORLD LAWS & PHENOMENA]\n";
        if (mods.empty()) {
            std::cout << "  None enacted yet.\n";
        }
        else {
            for (size_t i = 0; i < mods.size(); ++i) {
                std::cout << "  - " << mods[i].name;
                if (!mods[i].isPermanent) {
                    std::cout << " (" << mods[i].remainingTicks << " ticks left)";
                }
                else {
                    std::cout << " (Permanent Law)";
                }
                std::cout << "\n";
            }
        }
        const std::vector<Sector>& sectors = sim.GetSectors();
        const std::vector<Agent>& agents = sim.GetAgents();
        std::cout << "\n[WORLD SECTORS]\n";
        for (size_t i = 0; i < sectors.size(); ++i) {
            std::string ownerName = "Unclaimed";
            if (sectors[i].ownerAgentId >= 0 && sectors[i].ownerAgentId < static_cast<int>(agents.size())) {
                ownerName = agents[sectors[i].ownerAgentId].name;
            }
            std::cout << "  #" << sectors[i].id << " " << sectors[i].name
                << " (" << WorldCatalog::BiomeToString(sectors[i].biome) << ")"
                << " | Owner: " << ownerName
                << " | Food: " << sectors[i].foodSupply
                << " | Mat: " << sectors[i].materialSupply << "\n";
        }
        std::cout << "\n[CIVILIZATIONS]\n";
        for (size_t i = 0; i < agents.size(); ++i) {
            if (agents[i].population <= 0) {
                std::cout << "  * " << agents[i].name << " (" << agents[i].species << ") - EXTINCT\n";
                continue;
            }
            std::string regionName = "Unknown";
            if (agents[i].homeSectorId >= 0 && agents[i].homeSectorId < static_cast<int>(sectors.size())) {
                regionName = sectors[agents[i].homeSectorId].name;
            }
            std::cout << "  * [" << agents[i].id << "] " << agents[i].name << " (" << agents[i].species << ")"
                << " | Pop: " << agents[i].population
                << " | Food: " << agents[i].food
                << " | Mat: " << agents[i].materials
                << " | Aggr: " << agents[i].aggression
                << " | Region: " << regionName;
            if (agents[i].hasGuidance) {
                std::cout << " [Whisper: " << Sim::GoalToString(agents[i].suggestedGoal) << "]";
            }
            std::cout << "\n";
        }
        std::cout << "\n[WORLD CHRONICLE - RECENT EVENTS]\n";
        std::vector<SimEvent> recent = sim.GetRecentEvents(settings.defaultEventLogCount);
        if (recent.empty()) {
            std::cout << "  The world awaits its first spark...\n";
        }
        else {
            for (size_t i = 0; i < recent.size(); ++i) {
                std::cout << "  [T" << recent[i].tick << "] "
                    << Sim::CategoryTag(recent[i].category)
                    << recent[i].message << "\n";
            }
        }
        std::cout << "\n-----------------------------------------------------------------\n";
        std::cout << "  Simulation: " << (paused ? "PAUSED" : "RUNNING")
            << " | Speed: " << speedMultiplier << "x\n";
        std::cout << "  [P] Pause/Resume | [1] 1x | [2] 2x | [5] 5x\n";
        std::cout << "  [Enter] +1 Tick | [F] +" << settings.fastForwardStep << " Ticks\n";
        std::cout << "  [G] Guidance | [A] Achievements | [Q] Quit\n";
        std::cout << "-----------------------------------------------------------------\n";
        std::cout.flush();
    }

    void RunObserverSession(Sim& sim, Overseer& overseer, const GameSettings& settings) {
        using clock = std::chrono::steady_clock;
        sim.EvaluateMilestones(&overseer);
        bool running = true;
        bool paused = false;
        int speedMultiplier = 1;
        constexpr double secondsPerTick = 1.0;
        auto previousFrame = clock::now();
        auto lastRender = clock::now();
        std::chrono::duration<double> accumulator(0.0);
        RenderObserverHUD(sim, overseer, settings, paused, speedMultiplier);
        while (running) {
            auto now = clock::now();
            std::chrono::duration<double> elapsed = now - previousFrame;
            previousFrame = now;
            const double elapsedSeconds = std::min(elapsed.count(), 0.25);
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
                    break;
                case '1':
                    speedMultiplier = 1;
                    break;
                case '2':
                    speedMultiplier = 2;
                    break;
                case '5':
                    speedMultiplier = 5;
                    break;
                case 'f':
                case 'F':
                    sim.AdvanceTicks(settings.fastForwardStep, &overseer);
                    accumulator = std::chrono::duration<double>(0.0);
                    break;
                case '\r':
                case '\n':
                    sim.StepSingleTick(&overseer);
                    accumulator = std::chrono::duration<double>(0.0);
                    break;
                case 'g':
                case 'G':
                    paused = true;
                    HandleDivineGuidanceInput(sim);
                    accumulator = std::chrono::duration<double>(0.0);
                    previousFrame = clock::now();
                    break;
                case 'a':
                case 'A':
                    paused = true;
                    RenderAchievementsScreen(sim, overseer);
                    accumulator = std::chrono::duration<double>(0.0);
                    previousFrame = clock::now();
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
                }
            }
            if (now - lastRender >= std::chrono::milliseconds(250)) {
                RenderObserverHUD(sim, overseer, settings, paused, speedMultiplier);
                lastRender = now;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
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
                Sim sim;

                if (RunGenesisBiomes(sim, overseer) && RunGenesisRaces(sim, overseer)) {
                    RunObserverSession(sim, overseer, settings);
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








