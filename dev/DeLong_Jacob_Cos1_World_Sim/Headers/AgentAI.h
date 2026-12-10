#pragma once

class Sim;
struct Agent;

namespace AgentAI {
    bool TryApplyGuidance(Sim& sim, Agent& agent);
    void EvaluateNeeds(Sim& sim, Agent& agent);
    void ExecuteAction(Sim& sim, Agent& agent);
    void UpdatePopulationAndTraits(Sim& sim, Agent& agent);
}
