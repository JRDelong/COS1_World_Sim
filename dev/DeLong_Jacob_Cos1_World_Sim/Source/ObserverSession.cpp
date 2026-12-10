#include "ObserverSession.h"
#include "ConsoleUI.h"
#include "StoreUI.h"
#include <iostream>
#include <string>
#include <vector>
#include <conio.h>
#include <windows.h>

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
    ConsoleUI::ClearConsole();
    ConsoleUI::SetCursorVisible(false);

    m_running = true;
    m_previousFrame = std::chrono::steady_clock::now();

    const double baseTickInterval = 1.0;

    while (m_running) {
        auto currentFrame = std::chrono::steady_clock::now();
        std::chrono::duration<double> elapsed = currentFrame - m_previousFrame;
        m_previousFrame = currentFrame;

        ProcessInput();

        if (!m_paused && m_running) {
            m_accumulator += elapsed * static_cast<double>(m_speedMultiplier);
            while (m_accumulator.count() >= baseTickInterval) {
                m_sim.StepSingleTick(&m_overseer);
                m_accumulator -= std::chrono::duration<double>(baseTickInterval);
                m_needsRedraw = true;
            }
        }

        if (m_needsRedraw && m_running) {
            RenderHUD();
            m_needsRedraw = false;
        }

        Sleep(30);
    }

    m_sim.SaveCurrentProgress();
    ConsoleUI::SetCursorVisible(true);
}

void ObserverSession::ProcessInput() {
    if (!_kbhit()) {
        return;
    }

    int ch = _getch();
    if (ch == 0 || ch == 224) {
        _getch();
        return;
    }

    char key = static_cast<char>(toupper(ch));

    switch (key) {
    case ' ':
    case 'P':
        m_paused = !m_paused;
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

    case '3':
        m_speedMultiplier = 4;
        m_needsRedraw = true;
        break;

    case 'N':
        m_sim.StepSingleTick(&m_overseer);
        m_needsRedraw = true;
        break;

    case 'G':
        ConsoleUI::SetCursorVisible(true);
        HandleDivineGuidanceInput();
        ConsoleUI::SetCursorVisible(false);
        ConsoleUI::ClearConsole();
        m_needsRedraw = true;
        break;

    case 'S':
        ConsoleUI::SetCursorVisible(true);
        StoreUI::HandleStoreMenu(m_store, m_overseer, m_sim);
        ConsoleUI::SetCursorVisible(false);
        ConsoleUI::ClearConsole();
        m_needsRedraw = true;
        break;

    case 'A':
        ConsoleUI::SetCursorVisible(true);
        RenderAchievementsScreen();
        ConsoleUI::SetCursorVisible(false);
        ConsoleUI::ClearConsole();
        m_needsRedraw = true;
        break;

    case 'V':
        m_sim.SaveCurrentProgress();
        ConsoleUI::SetCursorVisible(true);
        ConsoleUI::PauseWithMessage("Progress saved to active profile.");
        ConsoleUI::SetCursorVisible(false);
        ConsoleUI::ClearConsole();
        m_needsRedraw = true;
        break;

    case 'Q':
    case 27: // ESC
        m_running = false;
        break;

    default:
        break;
    }
}

void ObserverSession::RenderHUD() const {
    ConsoleUI::ClearConsole();

    int width = ConsoleUI::GetVisibleConsoleWidth();
    int height = ConsoleUI::GetVisibleConsoleHeight();
    int dividerLen = (width > 80) ? 80 : (width > 10 ? width - 2 : 60);
    std::string divider(dividerLen, '=');
    std::string subDivider(dividerLen, '-');

    std::cout << divider << "\n";
    std::cout << "  WORLD SIMULATION - OBSERVER HUD | Tick: " << m_sim.GetCurrentTick()
        << " | Points: " << m_overseer.GetPoints()
        << " | Speed: " << (m_paused ? "PAUSED" : std::to_string(m_speedMultiplier) + "x") << "\n";
    std::cout << divider << "\n";

    std::cout << "  SECTORS:\n";
    const auto& sectors = m_sim.GetSectors();
    if (sectors.empty()) {
        std::cout << "    (None)\n";
    }
    else {
        for (const auto& s : sectors) {
            std::cout << "    [" << s.id << "] " << s.name
                << " | Food: " << s.foodSupply
                << " | Mat: " << s.materialSupply << "\n";
        }
    }

    std::cout << subDivider << "\n";

    std::cout << "  FACTIONS:\n";
    const auto& agents = m_sim.GetAgents();
    if (agents.empty()) {
        std::cout << "    (None)\n";
    }
    else {
        for (const auto& a : agents) {
            std::cout << "    [" << a.id << "] " << a.name << " (" << a.species << ")"
                << " | Pop: " << a.population
                << " | Sector: " << a.homeSectorId
                << " | Goal: " << Sim::GoalToString(a.currentGoal) << "\n";
        }
    }

    std::cout << subDivider << "\n";

    int usedLines = 12 + static_cast<int>(sectors.size()) + static_cast<int>(agents.size());
    int chronicleBudget = height - usedLines;
    if (chronicleBudget < 3) {
        chronicleBudget = 3;
    }
    if (chronicleBudget > 10) {
        chronicleBudget = 10;
    }

    std::cout << "  RECENT CHRONICLE:\n";
    auto events = m_sim.GetRecentEvents(chronicleBudget);
    if (events.empty()) {
        std::cout << "    No events recorded yet.\n";
    }
    else {
        for (const auto& ev : events) {
            std::cout << "    " << Sim::CategoryTag(ev.category) << " " << ev.message << "\n";
        }
    }

    std::cout << divider << "\n";
    std::cout << "  [Space/P] Pause  [1/2/3] Speed  [N] Next Tick  [G] Guidance  [S] Store  [A] Achievements  [V] Save  [Q] Exit\n";
}

void ObserverSession::HandleDivineGuidanceInput() {
    ConsoleUI::ClearConsole();
    ConsoleUI::PrintHeader("DIVINE GUIDANCE");

    const auto& agents = m_sim.GetAgents();
    if (agents.empty()) {
        std::cout << "  No active factions available to guide.\n";
        ConsoleUI::PauseForEnter();
        return;
    }

    for (size_t i = 0; i < agents.size(); ++i) {
        std::cout << "  [" << (i + 1) << "] " << agents[i].name
            << " (Current Goal: " << Sim::GoalToString(agents[i].currentGoal) << ")\n";
    }
    std::cout << "  [0] Cancel\n\n";
    std::cout << "  Select a faction: ";

    std::string input;
    std::getline(std::cin, input);

    int factionChoice = -1;
    if (!ConsoleUI::TryParseChoice(input, 0, static_cast<int>(agents.size()), factionChoice) || factionChoice == 0) {
        return;
    }

    int targetAgentId = agents[factionChoice - 1].id;

    std::cout << "\n  Select New Goal:\n";
    std::cout << "  [1] Gather Food\n";
    std::cout << "  [2] Gather Materials\n";
    std::cout << "  [3] Expand\n";
    std::cout << "  [4] Trade\n";
    std::cout << "  [5] Raid\n";
    std::cout << "  [0] Cancel\n\n";
    std::cout << "  Choice: ";

    std::getline(std::cin, input);
    int goalChoice = -1;
    if (!ConsoleUI::TryParseChoice(input, 0, 5, goalChoice) || goalChoice == 0) {
        return;
    }

    AgentGoal selectedGoal = static_cast<AgentGoal>(goalChoice - 1);
    if (m_sim.SuggestAgentGoal(targetAgentId, selectedGoal)) {
        ConsoleUI::PauseWithMessage("Divine guidance sent to " + agents[factionChoice - 1].name + ".");
    }
    else {
        ConsoleUI::PauseWithMessage("Could not apply divine guidance.");
    }
}

void ObserverSession::RenderAchievementsScreen() const {
    ConsoleUI::ClearConsole();
    ConsoleUI::PrintHeader("PROFILE ACHIEVEMENTS");

    Profile* activeProfile = m_sim.GetActiveProfile();
    if (!activeProfile) {
        std::cout << "  No active profile attached.\n";
    }
    else if (activeProfile->unlockedAchievements.empty()) {
        std::cout << "  No achievements unlocked yet.\n";
    }
    else {
        for (const auto& ach : activeProfile->unlockedAchievements) {
            std::cout << "  * " << ach << "\n";
        }
    }
    ConsoleUI::PauseForEnter("\n  Press Enter to return to Observer HUD...");
}
