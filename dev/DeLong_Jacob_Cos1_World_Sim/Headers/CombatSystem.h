#pragma once

class Sim;
struct Agent;
struct Sector;

namespace CombatSystem {
    void ResolveRaid(Sim& sim, Agent& attacker, Sector& target);
}
