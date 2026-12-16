#include "ObserverSession.h"
#include "ConsoleUI.h"
#include "StoreUI.h"
#include <iostream>
#include <string>
#include <vector>

ObserverSession::ObserverSession(Sim& sim, Overseer& overseer, Store& store, const GameSettings& settings)
    : m_sim(sim),
    m_overseer(overseer),
    m_store(store),
    m_settings(settings),
    m_running(false),
    m_paused(true),
    m_needsRedraw(true),
    m_speedMultiplier(1),
    m_previousFrame(std::chrono::steady_clock::now()),
    m_accumulator(std::chrono::duration<double>::zero()) {
}

void ObserverSession::Run() {
    m_running = true;
    m_needsRedraw = true;

    while (m_running) {
        if (m_needsRedraw) {
            RenderHUD();
            m_needsRedraw = false;
        }
        ProcessInput();
    }
}

void ObserverSession::ProcessInput() {
    std::string input;
    if (!std::getline(std::cin, input)) {
        m_sim.SaveCurrentProgress();
        m_running = false;
        return;
    }

    if (input == "q" || input == "Q") {
        m_sim.SaveCurrentProgress();
        m_running = false;
        return;
    }
    else if (input.empty() || input == "t" || input == "T") {
        m_sim.AdvanceTicks(1, &m_overseer);
        m_needsRedraw = true;
    }
    else if (input == "f" || input == "F") {
        int stepCount = m_settings.fastForwardStep > 0 ? m_settings.fastForwardStep : 10;
        m_sim.AdvanceTicks(stepCount, &m_overseer);
        m_needsRedraw = true;
    }
    else if (input == "c" || input == "C") {
        std::cout << "\n  Enter custom number of ticks to advance (1 - 1000): ";
        std::string tickInput;
        if (std::getline(std::cin, tickInput)) {
            int customTicks = 0;
            if (ConsoleUI::TryParseChoice(tickInput, 1, 1000, customTicks)) {
                m_sim.AdvanceTicks(customTicks, &m_overseer);
            }
            else {
                ConsoleUI::PauseWithMessage("Invalid tick count. Enter a whole number between 1 and 1000.");
            }
        }
        m_needsRedraw = true;
    }
    else if (input == "g" || input == "G") {
        HandleDivineGuidanceInput();
        m_needsRedraw = true;
    }
    else if (input == "s" || input == "S") {
        StoreUI::HandleStoreMenu(m_store, m_overseer, m_sim);
        m_needsRedraw = true;
    }
    else if (input == "a" || input == "A") {
        RenderAchievementsScreen();
        m_needsRedraw = true;
    }
    else if (input == "v" || input == "V") {
        m_sim.SaveCurrentProgress();
        ConsoleUI::PauseWithMessage("Profile and milestones saved.");
        m_needsRedraw = true;
    }
    else {
        ConsoleUI::PauseWithMessage("Unknown command. Use [Enter]/[T], [F], [C], [G], [S], [A], [V], or [Q].");
        m_needsRedraw = true;
    }
}

void ObserverSession::RenderHUD() const {
    ConsoleUI::ClearConsole();
    std::cout << "=================================================================\n";
    std::cout << "  WORLD KEEPER - ACTIVE OBSERVATION\n";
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
            std::cout << "    - " << sectors[i].name
                << " (" << WorldCatalog::BiomeToString(sectors[i].biome) << ")"
                << " | Food: " << sectors[i].foodSupply
                << " | Materials: " << sectors[i].materialSupply << "\n";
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

            std::cout << "    [" << (i + 1) << "] " << ConsoleUI::FormatAgentLabel(agents[i])
                << " | Home: " << homeName
                << " | Pop: " << agents[i].population
                << " | Food: " << agents[i].food
                << " | Mat: " << agents[i].materials
                << " | Goal: " << Sim::GoalToString(agents[i].currentGoal) << "\n";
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
            std::cout << "    [Tick " << events[i].tick << "] "
                << Sim::CategoryTag(events[i].category) << " "
                << events[i].message << "\n";
        }
    }

    ConsoleUI::PrintDivider();
    std::cout << "  [Enter/T] +1 Tick   [F] Fast-Forward (+" << m_settings.fastForwardStep << ")   [C] Custom Ticks\n";
    std::cout << "  [G] Divine Guidance [S] Overseer Store         [A] Achievements\n";
    std::cout << "  [V] Save Progress   [Q] Save & Exit to Hub\n";
    ConsoleUI::PrintDivider();
    std::cout << "Command: ";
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





