#pragma once

#include "MainMenu.h"
#include "Sim.h"
#include "Store.h"
#include <chrono>

class ObserverSession {
public:
    ObserverSession(Sim& sim, Overseer& overseer, Store& store, const GameSettings& settings);
    void Run();

private:
    void ProcessInput();
    void RenderHUD() const;
    void HandleDivineGuidanceInput();
    void RenderAchievementsScreen() const;

    Sim& m_sim;
    Overseer& m_overseer;
    Store& m_store;
    const GameSettings& m_settings;

    bool m_running;
    bool m_paused;
    bool m_needsRedraw;
    int m_speedMultiplier;
    std::chrono::steady_clock::time_point m_previousFrame;
    std::chrono::duration<double> m_accumulator;
};