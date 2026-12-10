#include "ObserverSession.h"
#include "ConsoleUI.h"
#include "StoreUI.h"
#include "SimTypes.h"
#include "WorldData.h"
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
    int dividerLen = (width > 100) ? 100 : (width > 10 ? width - 1 : 60);
    std::string divider(dividerLen, '=');
    std::string subDivider(dividerLen, '-');

    std::cout << divider << "\n";
    std::string headerStatus = "WORLD SIMULATION - OBSERVER HUD | Tick: " + std::to_string(m_sim.GetCurrentTick())
        + " | OP: " + std::to_string(m_overseer.GetPoints())
        + " | Speed: " + (m_paused ? "PAUSED" : std::to_string(m_speedMultiplier) + "x");
    ConsoleUI::PrintWrapped(headerStatus, 2, dividerLen);
    std::cout << divider << "\n";

    // Sectors
    std::cout << "  SECTORS:\n";
    const auto& sectors = m_sim.GetSectors();
    if (sectors.empty()) {
        std::cout << "    (None)\n";
    }
    else {
        for (const auto& s : sectors) {
            std::string sectorLine = "[" + std::to_string(s.id) + "] " + s.name
                + " (" + WorldCatalog::BiomeToString(s.biome) + ")"
                + " | Food: " + std::to_string(s.foodSupply)
                + " | Mat: " + std::to_string(s.materialSupply)
                + " | Owner: " + (s.ownerAgentId == -1 ? "Unclaimed" : std::to_string(s.ownerAgentId));
            ConsoleUI::PrintWrapped(sectorLine, 4, dividerLen);
        }
    }

    std::cout << subDivider << "\n";

    // Agents / Factions
    std::cout << "  FACTIONS:\n";
    const auto& agents = m_sim.GetAgents();
    if (agents.empty()) {
        std::cout << "    (None)\n";
    }
    else {
        for (const auto& a : agents) {
            std::string agentLine = "[" + std::to_string(a.id) + "] " + a.name + " (" + a.species + ")"
                + " | Pop: " + std::to_string(a.population)
                + " | Food: " + std::to_string(a.food)
                + " | Mat: " + std::to_string(a.materials)
                + " | Sector: " + std::to_string(a.homeSectorId)
                + " | Goal: " + Sim::GoalToString(a.currentGoal);
            ConsoleUI::PrintWrapped(agentLine, 4, dividerLen);
        }
    }

    std::cout << subDivider << "\n";

    // Chronicle / Event Log scaled to remaining console height
    int usedLines = 13 + static_cast<int>(sectors.size()) + static_cast<int>(agents.size());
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
            std::string eventLine = "[T" + std::to_string(ev.tick) + "] " + Sim::CategoryTag(ev.category) + " " + ev.message;
            ConsoleUI::PrintWrapped(eventLine, 4, dividerLen);
        }
    }

    std::cout << divider << "\n";
    ConsoleUI::PrintWrapped("[Space/P] Pause  [1/2/3] Speed  [N] Next Tick  [G] Guidance  [S] Store  [A] Achievements  [V] Save  [Q] Exit", 2, dividerLen);
}

void ObserverSession::HandleDivineGuidanceInput() {
    ConsoleUI::ClearConsole();
    ConsoleUI::PrintHeader("DIVINE GUIDANCE");

    const auto& agents = m_sim.GetAgents();
    if (agents.empty()) {
        ConsoleUI::PrintWrapped("No active factions available to guide.", 2);
        ConsoleUI::PauseForEnter();
        return;
    }

    for (size_t i = 0; i < agents.size(); ++i) {
        std::string factionLine = "[" + std::to_string(i + 1) + "] " + agents[i].name
            + " (Current Goal: " + Sim::GoalToString(agents[i].currentGoal) + ")";
        ConsoleUI::PrintWrapped(factionLine, 2);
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
    std::cout << "  [1] Forage\n";
    std::cout << "  [2] Farm\n";
    std::cout << "  [3] Expand\n";
    std::cout << "  [4] Trade\n";
    std::cout << "  [5] Fortify\n";
    std::cout << "  [6] Raid\n";
    std::cout << "  [0] Cancel\n\n";
    std::cout << "  Choice: ";

    std::getline(std::cin, input);
    int goalChoice = -1;
    if (!ConsoleUI::TryParseChoice(input, 0, 6, goalChoice) || goalChoice == 0) {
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
    ConsoleUI::PrintHeader("NEW GAME ACHIEVEMENTS");

    const auto& tracker = m_sim.GetAchievements();
    Profile* activeProfile = m_sim.GetActiveProfile();

    std::string summaryLine = "Current World Unlocked: " + std::to_string(tracker.GetUnlockedCount())
        + " / " + std::to_string(tracker.GetTotalCount());
    ConsoleUI::PrintWrapped(summaryLine, 2);
    ConsoleUI::PrintDivider();

    for (const auto& item : tracker.GetAll()) {
        bool earnedOnProfile = false;
        if (activeProfile) {
            for (const auto& recorded : activeProfile->unlockedAchievements) {
                if (recorded == item.id || recorded == item.title) {
                    earnedOnProfile = true;
                    break;
                }
            }
        }

        std::string statusLine = std::string(item.unlocked ? "[UNLOCKED] " : "[LOCKED]   ")
            + item.title + " (+" + std::to_string(item.rewardPoints) + " OP)"
            + (earnedOnProfile ? " [Profile Record]" : "");
        ConsoleUI::PrintWrapped(statusLine, 2);
        ConsoleUI::PrintWrapped(item.description, 13);
    }
    ConsoleUI::PauseForEnter("\n  Press Enter to return to Observer HUD...");
}
