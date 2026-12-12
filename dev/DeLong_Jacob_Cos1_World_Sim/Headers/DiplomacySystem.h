
class Sim;
struct Agent;

namespace DiplomacySystem {
    int GetRelation(const Agent& a, int otherId);
    void ModifyRelation(Agent& a, Agent& b, int delta);
    void ProcessInterFactionReactions(Sim& sim);
}
