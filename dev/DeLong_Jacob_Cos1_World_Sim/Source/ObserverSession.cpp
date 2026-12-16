#include "ObserverSession.h"
#include "ConsoleUI.h"
#include "StoreUI.h"
#include <chrono>
#include <conio.h>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

namespace {
    constexpr double kBaseTickIntervalSeconds = 5.0; // x1 = 1 tick per 5s, x2 = 2.5s, x5 = 1s
}

ObserverSession::ObserverSession(Sim& sim, Overseer& overseer, Store& store, const GameSettings& settings)
    : m_sim(sim),
    m_overseer(overseer),
    m_store(store),
    m_settings(settings),
    m_running(false),
    m_paused(false),
    m_needsRedraw(true),
    m_speedMultiplier(1),
    m_previousFrame(std::chrono::steady_clock::now()),
    m_accumulator(std::chrono::duration<double>::zero()) {
}

void ObserverSession::Run() {
    m_running = true;
    m_paused = false;
    m_needsRedraw = true;
    m_previousFrame = std::chrono::steady_clock::now();
    m_accumulator = std::chrono::duration<double>::zero();

    ConsoleUI::SetCursorVisible(false);

    while (m_running) {
        auto now = std::chrono::steady_clock::now();
        std::chrono::duration<double> delta = now - m_previousFrame;
        m_previousFrame = now;

        if (!m_paused) {
            m_accumulator += delta * static_cast<double>(m_speedMultiplier);
            const std::chrono::duration<double> tickInterval(kBaseTickIntervalSeconds);

            while (m_accumulator >= tickInterval) {
                m_sim.AdvanceTicks(1, &m_overseer);
                m_accumulator -= tickInterval;
                m_needsRedraw = true;
            }
        }

        if (_kbhit()) {
            ProcessInput();
        }

        if (m_needsRedraw && m_running) {
            RenderHUD();
            m_needsRedraw = false;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(30));
    }

    ConsoleUI::SetCursorVisible(true);
}

void ObserverSession::ProcessInput() {
    int ch = _getch();
    if (ch == 0 || ch == 224) {
        int extended = _getch();
        (void)extended;
        return;
    }

    switch (ch) {
    case ' ':
    case 'p':
    case 'P': {
        m_paused = !m_paused;
        m_previousFrame = std::chrono::steady_clock::now();
        m_needsRedraw = true;
        break;
    }
    case '1': {
        m_speedMultiplier = 1;
        m_paused = false;
        m_needsRedraw = true;
        break;
    }
    case '2': {
        m_speedMultiplier = 2;
        m_paused = false;
        m_needsRedraw = true;
        break;
    }
    case '3':
    case '5': {
        m_speedMultiplier = 5;
        m_paused = false;
        m_needsRedraw = true;
        break;
    }
    case 'f':
    case 'F': {
        int stepCount = m_settings.fastForwardStep > 0 ? m_settings.fastForwardStep : 10;
        m_sim.AdvanceTicks(stepCount, &m_overseer);
        m_needsRedraw = true;
        break;
    }
    case 'g':
    case 'G': {
        ConsoleUI::SetCursorVisible(true);
        HandleDivineGuidanceInput();
        ConsoleUI::SetCursorVisible(false);
        m_previousFrame = std::chrono::steady_clock::now();
        m_needsRedraw = true;
        break;
    }
    case 's':
    case 'S': {
        ConsoleUI::SetCursorVisible(true);
        StoreUI::HandleStoreMenu(m_store, m_overseer, m_sim);
        ConsoleUI::SetCursorVisible(false);
        m_previousFrame = std::chrono::steady_clock::now();
        m_needsRedraw = true;
        break;
    }
    case 'a':
    case 'A': {
        ConsoleUI::SetCursorVisible(true);
        RenderAchievementsScreen();
        ConsoleUI::SetCursorVisible(false);
        m_previousFrame = std::chrono::steady_clock::now();
        m_needsRedraw = true;
        break;
    }
    case 'v':
    case 'V': {
        ConsoleUI::SetCursorVisible(true);
        m_sim.SaveCurrentProgress();
        ConsoleUI::PauseWithMessage("Profile and milestones saved.");
        ConsoleUI::SetCursorVisible(false);
        m_previousFrame = std::chrono::steady_clock::now();
        m_needsRedraw = true;
        break;
    }
    case 'q':
    case 'Q': {
        m_sim.SaveCurrentProgress();
        m_running = false;
        break;
    }
    default:
        break;
    }
}

void ObserverSession::RenderHUD() const {
    ConsoleUI::ClearConsole();
    std::string speedText = m_paused ? "PAUSED" : ("x" + std::to_string(m_speedMultiplier));

    std::cout << "=================================================================\n";
    std::cout << "  WORLD KEEPER - ACTIVE OBSERVATION [" << speedText << "]\n";
    std::cout << "  Tick: " << m_sim.GetCurrentTick()
        << "  |  Overseer Points: " << m_overseer.GetPoints() << " OP"
        << "  |  Sectors: " << m_sim.GetSectors().size()
        << "  |  Races: " << m_sim.GetAgents().size() << "\n";
    std::cout << "=================================================================\n\n";

    std::cout << "  [WORLD SECTORS]\n";
    const std::vector<Sector>& sectors = m_sim.GetSectors();
    if (sectors.empty()) {
        std::cout << "    None manifested.\n";
    }
    else {
        for (std::size_t i = 0; i < sectors.size(); ++i) {
            std::string sectorLine = "- " + sectors[i].name
                + " (" + WorldCatalog::BiomeToString(sectors[i].biome) + ")"
                + " | Food: " + std::to_string(sectors[i].foodSupply)
                + " | Materials: " + std::to_string(sectors[i].materialSupply);
            ConsoleUI::PrintWrapped(sectorLine, 4);
        }
    }
    std::cout << "\n";

    std::cout << "  [SENTIENT CIVILIZATIONS]\n";
    const std::vector<Agent>& agents = m_sim.GetAgents();
    if (agents.empty()) {
        std::cout << "    None awakened.\n";
    }
    else {
        for (std::size_t i = 0; i < agents.size(); ++i) {
            std::string homeName = "Unknown";
            for (std::size_t s = 0; s < sectors.size(); ++s) {
                if (sectors[s].id == agents[i].homeSectorId) {
                    homeName = sectors[s].name;
                    break;
                }
            }

            std::string agentLine = "[" + std::to_string(i + 1) + "] " + ConsoleUI::FormatAgentLabel(agents[i])
                + " | Home: " + homeName
                + " | Pop: " + std::to_string(agents[i].population)
                + " | Food: " + std::to_string(agents[i].food)
                + " | Mat: " + std::to_string(agents[i].materials)
                + " | Goal: " + Sim::GoalToString(agents[i].currentGoal);
            ConsoleUI::PrintWrapped(agentLine, 4);
        }
    }
    std::cout << "\n";

    std::cout << "  [RECENT CHRONICLE]\n";
    int logLimit = m_settings.defaultEventLogCount > 0 ? m_settings.defaultEventLogCount : 10;
    std::vector<SimEvent> events = m_sim.GetRecentEvents(logLimit);
    if (events.empty()) {
        std::cout << "    The world awaits its first breath...\n";
    }
    else {
        for (std::size_t i = 0; i < events.size(); ++i) {
            std::string eventLine = "[Tick " + std::to_string(events[i].tick) + "] "
                + Sim::CategoryTag(events[i].category) + " "
                + events[i].message;
            ConsoleUI::PrintWrapped(eventLine, 4);
        }
    }

    ConsoleUI::PrintDivider();
    std::cout << "  [Space/P] Pause/Resume   [1] x1   [2] x2   [3/5] x5   [F] Fast-Forward (+" << m_settings.fastForwardStep << ")\n";
    std::cout << "  [G] Divine Guidance      [S] Overseer Store           [A] Achievements\n";
    std::cout << "  [V] Save Progress        [Q] Save & Exit to Hub\n";
    ConsoleUI::PrintDivider();
}

void ObserverSession::HandleDivineGuidanceInput() {
    const std::vector<Agent>& agents = m_sim.GetAgents();
    if (agents.empty()) {
        ConsoleUI::PauseWithMessage("No sentient civilizations exist to guide.");
        return;
    }

    ConsoleUI::ClearConsole();
    ConsoleUI::PrintHeader("DIVINE GUIDANCE - SUGGEST CIVILIZATION GOAL");

    for (std::size_t i = 0; i < agents.size(); ++i) {
        std::cout << "  [" << (i + 1) << "] " << ConsoleUI::FormatAgentLabel(agents[i])
            << " (Current Goal: " << Sim::GoalToString(agents[i].currentGoal) << ")\n";
    }
    std::cout << "  [Q] Cancel\n";
    ConsoleUI::PrintDivider();
    std::cout << "Select civilization number: ";

    std::string targetInput;
    if (!std::getline(std::cin, targetInput) || targetInput == "q" || targetInput == "Q") {
        return;
    }

    int targetChoice = 0;
    if (!ConsoleUI::TryParseChoice(targetInput, 1, static_cast<int>(agents.size()), targetChoice)) {
        ConsoleUI::PauseWithMessage("Invalid civilization selection.");
        return;
    }

    const Agent& target = agents[static_cast<std::size_t>(targetChoice - 1)];

    std::cout << "\n  Suggest Goal for " << target.name << ":\n";
    std::cout << "    [1] Forage\n";
    std::cout << "    [2] Farm\n";
    std::cout << "    [3] Expand\n";
    std::cout << "    [4] Trade\n";
    std::cout << "    [5] Fortify\n";
    std::cout << "    [6] Raid\n";
    std::cout << "    [Q] Cancel\n";
    std::cout << "  Select goal: ";

    std::string goalInput;
    if (!std::getline(std::cin, goalInput) || goalInput == "q" || goalInput == "Q") {
        return;
    }

    int goalChoice = 0;
    if (!ConsoleUI::TryParseChoice(goalInput, 1, 6, goalChoice)) {
        ConsoleUI::PauseWithMessage("Invalid goal selection.");
        return;
    }

    AgentGoal chosenGoal = AgentGoal::Forage;
    switch (goalChoice) {
    case 1: chosenGoal = AgentGoal::Forage; break;
    case 2: chosenGoal = AgentGoal::Farm; break;
    case 3: chosenGoal = AgentGoal::Expand; break;
    case 4: chosenGoal = AgentGoal::Trade; break;
    case 5: chosenGoal = AgentGoal::Fortify; break;
    case 6: chosenGoal = AgentGoal::Raid; break;
    default: break;
    }

    if (m_sim.SuggestAgentGoal(target.id, chosenGoal)) {
        ConsoleUI::PauseWithMessage("Whispered guidance to " + target.name + ": focus on " + Sim::GoalToString(chosenGoal) + ".");
    }
    else {
        ConsoleUI::PauseWithMessage("Unable to guide " + target.name + " right now.");
    }
}
void ObserverSession::RenderAchievementsScreen() const {
    ConsoleUI::ClearConsole();
    ConsoleUI::PrintHeader("SESSION ACHIEVEMENTS");
    const auto& achievements = m_sim.GetAchievements().GetAll();
    if (achievements.empty()) {
        ConsoleUI::PrintWrapped("No achievements configured.", 2);
    }
    else {
        for (const auto& item : achievements) {
            std::string statusTag = item.unlocked ? "[UNLOCKED] " : "[LOCKED]   ";
            std::string header = statusTag + item.title + " (+" + std::to_string(item.rewardPoints) + " OP)";
            ConsoleUI::PrintWrapped(header, 2);
            ConsoleUI::PrintWrapped(item.description, 13);
        }
    }
    ConsoleUI::PauseWithMessage();
}





