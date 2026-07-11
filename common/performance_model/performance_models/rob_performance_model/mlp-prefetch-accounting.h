/*
* Courtesy to Adnan Hasnat, Wim Heirman and Shoaib Akram. (2024). This file is directly incorporated
* from their original open-sourced MLP stack implementation found here: https://github.com/Tridecatrix/mlp-stacks-sniper.
*/
#ifndef __MLP_PREFETCHES
#define __MLP_PREFETCHES

#include "subsecond_time.h"
#include "mlp-memory-levels.h"
#include <list>

// statistics for a particular prefetch that are relevant to MLP calculation
class MLPPrefetchStats {
    public:
    
    SubsecondTime start_time;
    SubsecondTime end_time;
    MLPMemoryLevels::memlevel_t start_level;
    MLPMemoryLevels::memlevel_t end_level;

    // public constructors
    MLPPrefetchStats(SubsecondTime s_time, 
                     SubsecondTime e_time, 
                    MLPMemoryLevels::memlevel_t s_level,
                    MLPMemoryLevels::memlevel_t e_level)
        : start_time(s_time)
        , end_time(e_time)
        , start_level(s_level)
        , end_level(e_level)
    {}
};

// used by cache_cntlr.cc to broadcast information for new prefetches, and by rob_timer.cc which consumes
// prefetches and adds them to MLP counts. shared, and defined in cache_cntlr.cc.
extern std::list<MLPPrefetchStats *> prefetchesLog;

#endif /* __MLP__PREFETCHES */