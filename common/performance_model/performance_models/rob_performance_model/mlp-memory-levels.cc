/*
* Courtesy to Adnan Hasnat, Wim Heirman and Shoaib Akram. (2024). This file is forked
* from their original open-sourced MLP stack implementation found here: https://github.com/Tridecatrix/mlp-stacks-sniper.
*/
#include "mlp-memory-levels.h"
#include "config.hpp"
#include "stats.h"
#include "log.h"

const char * MemLevelString(MLPMemoryLevels::memlevel_t memlevel) {

    switch (memlevel) {
        case MLPMemoryLevels::DEPENDENCY_BOUND:    return "DP_BOUND";
        case MLPMemoryLevels::SPECTRE_BOUND:       return "SPECTRE_BOUND";
        case MLPMemoryLevels::STRUCTURAL_BOUND:    return "ST_BOUND";
        case MLPMemoryLevels::L1:                  return "L1";
        case MLPMemoryLevels::L2:                  return "L2";
        case MLPMemoryLevels::L3:                  return "L3";
        case MLPMemoryLevels::L4:                  return "L4";
        case MLPMemoryLevels::NUCA_LLC:            return "NUCA_LLC";
        case MLPMemoryLevels::DRAM_CACHE:          return "DRAM_CACHE";
        case MLPMemoryLevels::DRAM:                return "DRAM";
        default:                                   return "????";
    }
}

bool MemLevelIsValid(MLPMemoryLevels::memlevel_t memlevel) {
    // have additional checks to return invalid if a memory level doesn't actually exist 
    // in the processor configuration
    switch(memlevel) {
        case MLPMemoryLevels::L3: {
            return Sim()->getCfg()->getInt("perf_model/cache/levels") >= 3;
        }
        case MLPMemoryLevels::L4: {
            return Sim()->getCfg()->getInt("perf_model/cache/levels") >= 4;
        }
        case MLPMemoryLevels::NUCA_LLC: {
            return Sim()->getCfg()->getBool("perf_model/nuca/enabled");
        }
        case MLPMemoryLevels::DRAM_CACHE: {
            return Sim()->getCfg()->getBool("perf_model/dram/cache/enabled");
        }
        default: {
            const char * name = MemLevelString(memlevel);
            if (name[0] == '?')
                return false;
            else
                return true;
        }
    }
}

MLPMemoryLevels::memlevel_t HitWhereToMemLevel(HitWhere::where_t hitWhere) {
    switch (hitWhere) {
        case HitWhere::L1_OWN:         return MLPMemoryLevels::L1;
        case HitWhere::L1_SIBLING:     return MLPMemoryLevels::L1;
        case HitWhere::L2_OWN:         return MLPMemoryLevels::L2;
        case HitWhere::L2_SIBLING:     return MLPMemoryLevels::L2;
        case HitWhere::L3_OWN:         return MLPMemoryLevels::L3;
        case HitWhere::L3_SIBLING:     return MLPMemoryLevels::L3;
        case HitWhere::L4_OWN:         return MLPMemoryLevels::L4;
        case HitWhere::L4_SIBLING:     return MLPMemoryLevels::L4;
        case HitWhere::NUCA_CACHE:     return MLPMemoryLevels::NUCA_LLC;
        case HitWhere::CACHE_REMOTE:   return MLPMemoryLevels::NUCA_LLC; 
        case HitWhere::DRAM_CACHE:     return MLPMemoryLevels::DRAM_CACHE;
        case HitWhere::DRAM:           return MLPMemoryLevels::DRAM;
        case HitWhere::DRAM_LOCAL:     return MLPMemoryLevels::DRAM;
        case HitWhere::DRAM_REMOTE:    return MLPMemoryLevels::DRAM;
        default:                       return MLPMemoryLevels::IGNORE;
    }
}

MLPMemoryLevels::memlevel_t MemComponentToMemLevel(MemComponent::component_t memComponent) {
    switch (memComponent) {
        case MemComponent::L1_DCACHE:          return MLPMemoryLevels::L1;
        case MemComponent::L2_CACHE:           return MLPMemoryLevels::L2;
        case MemComponent::L3_CACHE:           return MLPMemoryLevels::L3;
        case MemComponent::L4_CACHE:           return MLPMemoryLevels::L4;
        case MemComponent::LAST_LEVEL_CACHE:   LOG_PRINT_ERROR("Not sure where to map last level cache");
        case MemComponent::NUCA_CACHE:         return MLPMemoryLevels::NUCA_LLC;
        case MemComponent::DRAM_CACHE:         return MLPMemoryLevels::DRAM_CACHE;
        case MemComponent::DRAM:               return MLPMemoryLevels::DRAM;
        default:                               return MLPMemoryLevels::IGNORE;
    }
}