#pragma once

#include <string>
#include "SimTypes.h"

class Sim;

namespace PersonalitySystem {


    PersonalityArchetype ResolveArchetype(const Agent& agent);


    std::string GetStatusTag(const Agent& agent);

    int GetGuidanceComplianceMod(const Agent& agent, AgentGoal whisper);
    std::string GetGuidanceRefusalLog(const Agent& agent, AgentGoal whisper);

    bool ShouldTriggerSobrietyRaid(const Agent& agent);
    int GetExpandMaterialCost(const Agent& agent);
    int GetExpandComfortMaterials(const Agent& agent);
    int GetRaidAggressionFloor(const Agent& agent);
    int GetMinTradeRelation(const Agent& agent);
    int GetFortifyMaterialBonus(const Agent& agent);
    int GetAdaptabilityStep(const Agent& agent);

    void OnExpand(Sim& sim, Agent& agent, Sector& target);
    void OnTrade(Sim& sim, Agent& agent, Agent& partner, int tradeBonus);
    void OnFortify(Sim& sim, Agent& agent);
    void OnPreRaid(Agent& agent);

    void ProcessTickUpkeep(Sim& sim, Agent& agent);
}
