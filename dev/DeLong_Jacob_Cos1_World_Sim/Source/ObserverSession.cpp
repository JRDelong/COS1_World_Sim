#include "ObserverSession.h"
#include "ConsoleUI.h"
#include "StoreUI.h"
#include "WorldData.h"
#include <algorithm>
#include <conio.h>
#include <cstddef>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

ObserverSession::ObserverSession(Sim& sim, Overseer& overseer, Store& store, const GameSettings& settings)
    : m_sim(sim),
    m_overseer(overseer),
    m_store(store),
    m_settings(settings),
    m_running(true),
    m_paused(false),
    m_needsRedraw(true),
    m_speedMultiplier(1),
    m_previousFrame(std::chrono::steady_clock::now()),
    m_accumulator(0.0) {
}

void ObserverSession::Run() {
    using clock = std::chrono::steady_clock;
    constexpr double secondsPerTick = 10.0;
    constexpr int maxTicksPerFrame = 5;

    m_sim.EvaluateMilestones(&m_overseer);
    m_previousFrame = clock::now();

    ConsoleUI::ClearConsole();
    ConsoleUI::SetCursorVisible(false);

    while (m_running) {
        auto now = clock::now();
        std::chrono::duration<double> elapsed = now - m_previousFrame;
        m_previousFrame = now;
        const double elapsedSeconds = std::min<double>(elapsed.count(), 0.25);

        ProcessInput();

        if (!m_running) {
            break;
        }

        if (!m_paused) {
            m_accumulator += std::chrono::duration<double>(elapsedSeconds * m_speedMultiplier);
            int ticksThisFrame = 0;
            while (m_accumulator.count() >= secondsPerTick && ticksThisFrame < maxTicksPerFrame) {
                m_sim.StepSingleTick(&m_overseer);
                m_accumulator -= std::chrono::duration<double>(secondsPerTick);
                ++ticksThisFrame;
                m_needsRedraw = true;
            }
        }

        if (m_needsRedraw) {
            RenderHUD();
            m_needsRedraw = false;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(15));
    }

    ConsoleUI::SetCursorVisible(true);
}

void ObserverSession::ProcessInput() {
    using clock = std::chrono::steady_clock;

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
            m_sim.SaveCurrentProgress();
            m_running = false;
            break;
        case 'v':
        case 'V':
            m_sim.SaveCurrentProgress();
            m_needsRedraw = true;
            break;
        case 'p':
        case 'P':
            m_paused = !m_paused;
            m_accumulator = std::chrono::duration<double>(0.0);
            m_needsRedraw = true;
            break;
        case '1':
            m_speedMultiplier = 1;
            m_needsRedraw = true;
            break;
        case '2':
            m_speedMultiplier = 2;
            m_needsRedraw = true;
            break;
        case '5':
            m_speedMultiplier = 5;
            m_needsRedraw = true;
            break;
        case 'f':
        case 'F':
            m_sim.AdvanceTicks(m_settings.fastForwardStep, &m_overseer);
            m_accumulator = std::chrono::duration<double>(0.0);
            m_needsRedraw = true;
            break;
        case '\r':
        case '\n':
            m_sim.StepSingleTick(&m_overseer);
            m_accumulator = std::chrono::duration<double>(0.0);
            m_needsRedraw = true;
            break;
        case 'g':
        case 'G':
            m_paused = true;
            ConsoleUI::SetCursorVisible(true);
            HandleDivineGuidanceInput();
            ConsoleUI::SetCursorVisible(false);
            ConsoleUI::ClearConsole();
            m_accumulator = std::chrono::duration<double>(0.0);
            m_previousFrame = clock::now();
            m_needsRedraw = true;
            break;
        case 's':
        case 'S':
            m_paused = true;
            ConsoleUI::SetCursorVisible(true);
            GenesisUI::HandleStoreMenu(m_store, m_overseer, m_sim);
            ConsoleUI::SetCursorVisible(false);
            ConsoleUI::ClearConsole();
            m_accumulator = std::chrono::duration<double>(0.0);
            m_previousFrame = clock::now();
            m_needsRedraw = true;
            break;
        case 'a':
        case 'A':
            m_paused = true;
            ConsoleUI::SetCursorVisible(true);
            RenderAchievementsScreen();
            ConsoleUI::SetCursorVisible(false);
            ConsoleUI::ClearConsole();
            m_accumulator = std::chrono::duration<double>(0.0);
            m_previousFrame = clock::now();
            m_needsRedraw = true;
            break;
        }
    }
}

void ObserverSession::RenderAchievementsScreen() const {
    ConsoleUI::ClearConsole();
    const AchievementTracker& ach = m_sim.GetAchievements();
    std::cout << "=================================================================\n";
    std::cout << "  WORLD OVERSEER - ACHIEVEMENTS ("
        << ach.GetUnlockedCount() << " / " << ach.GetTotalCount() << ")\n";
    std::cout << "  Overseer Points Available: " << m_overseer.GetPoints() << " OP\n";
    std::cout << "=================================================================\n\n";
    const std::vector<AchievementItem>& items = ach.GetAll();
    for (std::size_t i = 0; i < items.size(); ++i) {
        std::cout << (items[i].unlocked ? "[UNLOCKED] " : "[LOCKED]   ")
            << items[i].title << " (+" << items[i].rewardPoints << " OP)\n"
            << "           " << items[i].description << "\n\n";
    }
    ConsoleUI::PauseForEnter("Press Enter to return to the Observer View...");
}

void ObserverSession::HandleDivineGuidanceInput() {
    ConsoleUI::ClearConsole();
    const std::vector<Agent>& agents = m_sim.GetAgents();
    std::cout << "=================================================================\n";
    std::cout << "  WORLD OVERSEER - DIVINE GUIDANCE (Indirect Whisper)\n";
    std::cout << "=================================================================\n";
    std::cout << "  Whisper a suggested action to a civilization. They may heed\n";
    std::cout << "  your guidance or ignore it based on hunger, pride, and nature.\n\n";
    std::cout << "  [ACTIVE CIVILIZATIONS]\n";
    for (std::size_t i = 0; i < agents.size(); ++i) {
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

    int chosenId = 0;
    if (!ConsoleUI::TryParseChoice(idInput, 0, static_cast<int>(agents.size()) - 1, chosenId) ||
        agents[static_cast<std::size_t>(chosenId)].population <= 0) {
        ConsoleUI::PauseForEnter("Invalid civilization ID. Press Enter to return...");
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
        ConsoleUI::PauseForEnter("Invalid goal selection. Press Enter to return...");
        return;
    }

    m_sim.SuggestAgentGoal(chosenId, chosenGoal);
    ConsoleUI::PauseForEnter("Whisper sent! Resume or advance a tick to see their reaction...");
}

void ObserverSession::RenderHUD() const {
    const int width = ConsoleUI::GetVisibleConsoleWidth();
    const int maxRows = ConsoleUI::GetVisibleConsoleHeight() - 1;
    const AchievementTracker& ach = m_sim.GetAchievements();
    const Profile* activeProf = m_sim.GetActiveProfile();

    std::vector<std::string> lines;
    lines.reserve(static_cast<std::size_t>(maxRows));
    ConsoleUI::AppendWrappedPaddedLine(lines, "=================================================================", width);
    ConsoleUI::AppendWrappedPaddedLine(lines,
        std::string("  WORLD OVERSEER - OBSERVER CONSOLE") +
        (activeProf ? ("  |  Profile: " + activeProf->profileName) : ""),
        width);
    ConsoleUI::AppendWrappedPaddedLine(lines,
        "  Tick: " + std::to_string(m_sim.GetCurrentTick()) +
        "  |  Overseer Points: " + std::to_string(m_overseer.GetPoints()) + " OP" +
        "  |  Achievements: " + std::to_string(ach.GetUnlockedCount()) + "/" + std::to_string(ach.GetTotalCount()),
        width);
    ConsoleUI::AppendWrappedPaddedLine(lines, "=================================================================", width);

    const std::vector<WorldModifier>& mods = m_sim.GetActiveModifiers();
    ConsoleUI::AppendWrappedPaddedLine(lines, "[ACTIVE WORLD LAWS & PHENOMENA]", width);
    if (mods.empty()) {
        ConsoleUI::AppendWrappedPaddedLine(lines, "  None enacted yet.", width);
    }
    else {
        for (std::size_t i = 0; i < mods.size(); ++i) {
            std::string modLine = "  - " + mods[i].name;
            if (!mods[i].isPermanent) {
                modLine += " (" + std::to_string(mods[i].remainingTicks) + " ticks left)";
            }
            else {
                modLine += " (Permanent Law)";
            }
            ConsoleUI::AppendWrappedPaddedLine(lines, modLine, width);
        }
    }
    const std::vector<Sector>& sectors = m_sim.GetSectors();
    const std::vector<Agent>& agents = m_sim.GetAgents();
    ConsoleUI::AppendWrappedPaddedLine(lines, "[WORLD SECTORS]", width);
    for (std::size_t i = 0; i < sectors.size(); ++i) {
        std::string ownerName = "Unclaimed";
        if (sectors[i].ownerAgentId >= 0 && sectors[i].ownerAgentId < static_cast<int>(agents.size())) {
            ownerName = agents[static_cast<std::size_t>(sectors[i].ownerAgentId)].name;
        }
        ConsoleUI::AppendWrappedPaddedLine(lines,
            "  #" + std::to_string(sectors[i].id) + " " + sectors[i].name +
            " (" + WorldCatalog::BiomeToString(sectors[i].biome) + ")" +
            " | Owner: " + ownerName +
            " | Food: " + std::to_string(sectors[i].foodSupply) +
            " | Mat: " + std::to_string(sectors[i].materialSupply),
            width);
    }
    ConsoleUI::AppendWrappedPaddedLine(lines, "[CIVILIZATIONS]", width);
    for (std::size_t i = 0; i < agents.size(); ++i) {
        if (agents[i].population <= 0) {
            ConsoleUI::AppendWrappedPaddedLine(lines,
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
        std::string allies;
        std::string rivals;
        for (std::size_t j = 0; j < agents.size(); ++j) {
            if (i == j || agents[j].population <= 0) {
                continue;
            }
            int rel = m_sim.GetRelation(agents[i], agents[j].id);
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
        ConsoleUI::AppendWrappedPaddedLine(lines, civLine, width);
    }
    std::vector<std::string> footer;
    ConsoleUI::AppendWrappedPaddedLine(footer, "-----------------------------------------------------------------", width);
    ConsoleUI::AppendWrappedPaddedLine(footer,
        std::string("  Simulation: ") + (m_paused ? "PAUSED" : "RUNNING") +
        " | Speed: " + std::to_string(m_speedMultiplier) + "x" +
        "  |  [P] Pause  [1/2/5] Speed  [Enter] +1  [F] +" + std::to_string(m_settings.fastForwardStep),
        width);
    ConsoleUI::AppendWrappedPaddedLine(footer,
        "  [G] Guidance  |  [S] Store  |  [A] Achievements  |  [V] Save Profile  |  [Q] Quit",
        width);
    ConsoleUI::AppendWrappedPaddedLine(footer, "-----------------------------------------------------------------", width);
    ConsoleUI::AppendWrappedPaddedLine(lines, "[WORLD CHRONICLE - RECENT EVENTS]", width);
    int chronicleBudget = maxRows - static_cast<int>(lines.size()) - static_cast<int>(footer.size());
    if (chronicleBudget < 2) {
        chronicleBudget = 2;
    }
    std::vector recent = m_sim.GetRecentEvents(m_settings.defaultEventLogCount);
    std::vector<std::string> chronicleLines;
    if (recent.empty()) {
        ConsoleUI::AppendWrappedPaddedLine(chronicleLines, "  The world awaits its first spark...", width);
    }
    else {
        for (std::size_t i = 0; i < recent.size(); ++i) {
            ConsoleUI::AppendWrappedPaddedLine(chronicleLines,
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
    for (std::size_t i = 0; i < footer.size(); ++i) {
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
    ConsoleUI::MoveCursorWindowTop();
    std::cout << frame;
    std::cout.flush();
}