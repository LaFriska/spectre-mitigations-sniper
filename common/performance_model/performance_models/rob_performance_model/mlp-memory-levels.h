/*
* Courtesy to Adnan Hasnat, Wim Heirman and Shoaib Akram. (2024). This file is forked
* from their original open-sourced MLP stack implementation found here: https://github.com/Tridecatrix/mlp-stacks-sniper.
*/
#ifndef __MLP_MEMLEVELS
#define __MLP_MEMLEVELS

#include <vector>
#include "hit_where.h"

// levels of memory hierarchy considered by MLP accounting, which collapses
// categories from HitWhere (e.g. DRAM_REMOTE, DRAM_LOCAL and DRAM are all counted as DRAM)
class MLPMemoryLevels {
    public:
    
    enum memlevel_t {
        ENUM_START, 
        DEPENDENCY_BOUND, // pre-L1 level counting hypothetical MLP from loads unable to issue due to dependencies
        SPECTRE_BOUND, // pre-L1 level counting hypothetical MLP from loads unable to issue due to spectre mitigations (DelayExecute, NoSpecLoad, variations of STT)
        STRUCTURAL_BOUND, // pre-L1 level counting hypothetical MLP from loads unable to issue due to structural hazards
        L1,
        L2,
        L3,
        L4,
        NUCA_LLC,
        DRAM_CACHE,
        DRAM,
        IGNORE, // for HitWheres that are ignored by the MLP accounting, e.g. prefetch no mappings
        NUM_MEMLEVELS
    };
};

const char * MemLevelString(MLPMemoryLevels::memlevel_t memlevel);
bool MemLevelIsValid(MLPMemoryLevels::memlevel_t memlevel);
MLPMemoryLevels::memlevel_t HitWhereToMemLevel(HitWhere::where_t hitWhere);
MLPMemoryLevels::memlevel_t MemComponentToMemLevel(MemComponent::component_t memComponent);

#endif /* __MLP_MEMLEVELS */