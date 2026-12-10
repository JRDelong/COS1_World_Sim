#pragma once

#include "Sim.h"
#include "Store.h"

namespace GenesisUI {
    void HandleStoreMenu(Store& store, Overseer& overseer, Sim& sim);
    bool RunGenesisBiomes(Sim& sim, Overseer& overseer, Store& store);
    bool RunGenesisRaces(Sim& sim, Overseer& overseer, Store& store);
}

