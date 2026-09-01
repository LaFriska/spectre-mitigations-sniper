/*This file is covered under the Interval Academic License, see LICENCE.academic
*
* Courtesy to Adnan Hasnat, Wim Heirman and Shoaib Akram. (2024). This file merges
* their original open-sourced MLP stack implementation found here: https://github.com/Tridecatrix/mlp-stacks-sniper.
*/

#include "rob_timer.h"

#include "dynamic_micro_op.h"
#include "inst_mode.h"
#include "log.h"
#include "simulator.h"
#include "subsecond_time.h"
#include "tools.h"
#include "stats.h"
#include "config.hpp"
#include "core_manager.h"
#include "itostr.h"
#include "performance_model.h"
#include "core_model.h"
#include "rob_contention.h"
#include "instruction.h"
#include "mlp-memory-levels.h"
#include "mlp-prefetch-accounting.h"
#include "thread.h"
#include "routine_tracer.h"

#include <cstdint>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <list>

// Define to get per-cycle printout of dispatch, issue, writeback stages
//#define DEBUG_PERCYCLE
//#define STOP_PERCYCLE

// Define to not skip any cycles, but assert that the skip logic is working fine
//#define ASSERT_SKIP

RobTimer::RobTimer(
         Core *core, PerformanceModel *_perf, const CoreModel *core_model,
         int misprediction_penalty,
         int dispatch_width,
         int window_size)
      
      // stores spectre mitigation config variables
      : spectre_mitigation(Sim()->getCfg()->hasKey("spectre_mitigation/type") ? Sim()->getCfg()->getString("spectre_mitigation/type") : "Baseline")

      , blockExplicitLoads(Sim()->getCfg()->getBoolDefault("spectre_mitigation/STT/blockExplicitLoads", true))
      , blockExplicitTimingArithmetic(Sim()->getCfg()->getBoolDefault("spectre_mitigation/STT/blockExplicitTimingArithmetic", true))
      , blockImplicitBranches(Sim()->getCfg()->getBoolDefault("spectre_mitigation/STT/blockImplicitBranches", true))
      , blockImplicitStoreLoadForwarding(Sim()->getCfg()->getBoolDefault("spectre_mitigation/STT/blockImplicitStoreLoadForwarding", false))
      , blockImplicitMemorySpeculation(Sim()->getCfg()->getBoolDefault("spectre_mitigation/STT/blockImplicitMemorySpeculation", false))

      , doPrintRob(Sim()->getCfg()->getBoolDefault("spectre_mitigation/printRob", false))

      , dispatchWidth(dispatch_width)
      , commitWidth(Sim()->getCfg()->getIntArray("perf_model/core/rob_timer/commit_width", core->getId()))
      , windowSize(window_size) // windowSize = ROB length = 96 for Core2
      , rsEntries(Sim()->getCfg()->getIntArray("perf_model/core/rob_timer/rs_entries", core->getId()))
      , misprediction_penalty(misprediction_penalty)
      , m_store_to_load_forwarding(Sim()->getCfg()->getBoolArray("perf_model/core/rob_timer/store_to_load_forwarding", core->getId()))
      , m_no_address_disambiguation(!Sim()->getCfg()->getBoolArray("perf_model/core/rob_timer/address_disambiguation", core->getId()))
      , inorder(Sim()->getCfg()->getBoolArray("perf_model/core/rob_timer/in_order", core->getId()))
      , m_core(core)
      , rob(window_size + 255)
      , m_num_in_rob(0)
      , m_rs_entries_used(0)
      , m_rob_contention(
         Sim()->getCfg()->getBoolArray("perf_model/core/rob_timer/issue_contention", core->getId())
         ? core_model->createRobContentionModel(core)
         : NULL)
      , now(core->getDvfsDomain())
      , frontend_stalled_until(SubsecondTime::Zero())
      , in_icache_miss(false)
      , last_store_done(SubsecondTime::Zero())
      , load_queue("rob_timer.load_queue", core->getId(), Sim()->getCfg()->getIntArray("perf_model/core/rob_timer/outstanding_loads", core->getId()))
      , store_queue("rob_timer.store_queue", core->getId(), Sim()->getCfg()->getIntArray("perf_model/core/rob_timer/outstanding_stores", core->getId()))
      , nextSequenceNumber(0)
      , will_skip(false)
      , time_skipped(SubsecondTime::Zero())
      , nstt_last_commit_cycle(0)
      , nstt_commits_this_cycle(0)
      , nstt_commit_initialized(false)
      , registerDependencies(new RegisterDependencies())
      , memoryDependencies(new MemoryDependencies())
      , perf(_perf)
      , m_cpiCurrentFrontEndStall(NULL)
      , m_mlp_histogram(Sim()->getCfg()->hasKey("perf_model/core/rob_timer/mlp_histogram", core->getId()) ?
                        Sim()->getCfg()->getBoolArray("perf_model/core/rob_timer/mlp_histogram", core->getId())
                        : 0)
      , m_mlp_count_interval(Sim()->getCfg()->hasKey("perf_model/core/rob_timer/mlp_histogram/count_interval", core->getId()) ?
                           Sim()->getCfg()->getIntArray("perf_model/core/rob_timer/mlp_histogram/count_interval", core->getId()) : 1)

      , vp(0)
      , s_total_cycles_blamed(0)
      , s_cycles_parallelism_denom(0)
{

   registerStatsMetric("rob_timer", core->getId(), "time_skipped", &time_skipped);

   for(int i = 0; i < MicroOp::UOP_SUBTYPE_SIZE; ++i)
   {
      m_uop_type_count[i] = 0;
      registerStatsMetric("rob_timer", core->getId(), String("uop_") + MicroOp::getSubtypeString(MicroOp::uop_subtype_t(i)), &m_uop_type_count[i]);
   }
   m_uops_total = 0;
   m_uops_x87 = 0;
   m_uops_pause = 0;
   registerStatsMetric("rob_timer", core->getId(), "uops_total", &m_uops_total);
   registerStatsMetric("rob_timer", core->getId(), "uops_x87", &m_uops_x87);
   registerStatsMetric("rob_timer", core->getId(), "uops_pause", &m_uops_pause);

   m_numSerializationInsns = 0;
   m_totalSerializationLatency = 0;

   registerStatsMetric("rob_timer", core->getId(), "numSerializationInsns", &m_numSerializationInsns);
   registerStatsMetric("rob_timer", core->getId(), "totalSerializationLatency", &m_totalSerializationLatency);

   m_totalHiddenDCacheLatency = 0;
   registerStatsMetric("rob_timer", core->getId(), "totalHiddenDCacheLatency", &m_totalHiddenDCacheLatency);

   m_numMfenceInsns = 0;
   m_totalMfenceLatency = 0;

   registerStatsMetric("rob_timer", core->getId(), "numMfenceInsns", &m_numMfenceInsns);
   registerStatsMetric("rob_timer", core->getId(), "totalMfenceLatency", &m_totalMfenceLatency);

   m_cpiBase = SubsecondTime::Zero();
   m_cpiBranchPredictor = SubsecondTime::Zero();
   m_cpiSerialization = SubsecondTime::Zero();

   registerStatsMetric("rob_timer", core->getId(), "cpiBase", &m_cpiBase);
   registerStatsMetric("rob_timer", core->getId(), "cpiBranchPredictor", &m_cpiBranchPredictor);
   registerStatsMetric("rob_timer", core->getId(), "cpiSerialization", &m_cpiSerialization);
   registerStatsMetric("rob_timer", core->getId(), "cpiRSFull", &m_cpiRSFull);

   m_cpiInstructionCache.resize(HitWhere::NUM_HITWHERES, SubsecondTime::Zero());
   for (int h = HitWhere::WHERE_FIRST ; h < HitWhere::NUM_HITWHERES ; h++)
   {
      if (HitWhereIsValid((HitWhere::where_t)h))
      {
         String name = "cpiInstructionCache" + String(HitWhereString((HitWhere::where_t)h));
         registerStatsMetric("rob_timer", core->getId(), name, &(m_cpiInstructionCache[h]));
      }
   }
   m_cpiDataCache.resize(HitWhere::NUM_HITWHERES, SubsecondTime::Zero());
   for (int h = HitWhere::WHERE_FIRST ; h < HitWhere::NUM_HITWHERES ; h++)
   {
      if (HitWhereIsValid((HitWhere::where_t)h))
      {
         String name = "cpiDataCache" + String(HitWhereString((HitWhere::where_t)h));
         registerStatsMetric("rob_timer", core->getId(), name, &(m_cpiDataCache[h]));
      }
   }

   m_outstandingLongLatencyCycles = SubsecondTime::Zero();
   m_outstandingLongLatencyInsns = SubsecondTime::Zero();
   m_lastAccountedMemoryCycle = SubsecondTime::Zero();

   registerStatsMetric("rob_timer", core->getId(), "outstandingLongLatencyInsns", &m_outstandingLongLatencyInsns);
   registerStatsMetric("rob_timer", core->getId(), "outstandingLongLatencyCycles", &m_outstandingLongLatencyCycles);

   m_loads_count = 0;
   m_loads_latency = SubsecondTime::Zero();
   m_stores_count = 0;
   m_stores_latency = SubsecondTime::Zero();

   registerStatsMetric("rob_timer", core->getId(), "loads-count", &m_loads_count);
   registerStatsMetric("rob_timer", core->getId(), "loads-latency", &m_loads_latency);
   registerStatsMetric("rob_timer", core->getId(), "stores-count", &m_stores_count);
   registerStatsMetric("rob_timer", core->getId(), "stores-latency", &m_stores_latency);

   m_totalProducerInsDistance = 0;
   m_totalConsumers = 0;
   m_producerInsDistance.resize(windowSize, 0);

   registerStatsMetric("rob_timer", core->getId(), "totalProducerInsDistance", &m_totalProducerInsDistance);
   registerStatsMetric("rob_timer", core->getId(), "totalConsumers", &m_totalConsumers);
   for (unsigned int i = 0; i < m_producerInsDistance.size(); i++)
   {
      String name = "producerInsDistance[" + itostr(i) + "]";
      registerStatsMetric("rob_timer", core->getId(), name, &(m_producerInsDistance[i]));
   }

   if (m_mlp_histogram)
   {
      m_intervalsSinceLastCount = 0;
      m_timeSinceLastCount = SubsecondTime::Zero();

      m_outstandingLoads.resize(MLPMemoryLevels::NUM_MEMLEVELS);
      m_outstandingPrefetches.resize(MLPMemoryLevels::NUM_MEMLEVELS);
      m_timeAtLeastOneAccessOutstanding.resize(MLPMemoryLevels::NUM_MEMLEVELS, SubsecondTime::Zero());
      for (unsigned int h = MLPMemoryLevels::ENUM_START; h < MLPMemoryLevels::NUM_MEMLEVELS; h++)
      {
         if (MemLevelIsValid((MLPMemoryLevels::memlevel_t)h))
         {
            String name = String("timeAtLeastOneAccessOutstanding.") + MemLevelString((MLPMemoryLevels::memlevel_t)h);
            registerStatsMetric("rob_timer", core->getId(), name, &(m_timeAtLeastOneAccessOutstanding[h]));

            m_outstandingLoads[h].resize(MAX_OUTSTANDING, SubsecondTime::Zero());
            m_outstandingPrefetches[h].resize(MAX_OUTSTANDING, SubsecondTime::Zero());
            for(unsigned int i = 0; i < MAX_OUTSTANDING; ++i)
            {
               name = String("outstandingLoads.") + MemLevelString((MLPMemoryLevels::memlevel_t)h) + "[" + itostr(i) + "]";
               registerStatsMetric("rob_timer", core->getId(), name, &(m_outstandingLoads[h][i]));
               name = String("outstandingPrefetches.") + MemLevelString((MLPMemoryLevels::memlevel_t)h) + "[" + itostr(i) + "]";
               registerStatsMetric("rob_timer", core->getId(), name, &(m_outstandingPrefetches[h][i]));
            }
         }
      }

      m_outstandingLoadsAll.resize(MAX_OUTSTANDING, SubsecondTime::Zero());
      m_outstandingPrefetchesAll.resize(MAX_OUTSTANDING, SubsecondTime::Zero());

      String name = String("timeAtLeastOneAccessOutstandingAll");
      registerStatsMetric("rob_timer", core->getId(), name, &m_timeAtLeastOneAccessOutstandingAll);
      for(unsigned int i = 0; i < MAX_OUTSTANDING; ++i)
      {
         name = String("outstandingLoadsAll") + "[" + itostr(i) + "]";
         registerStatsMetric("rob_timer", core->getId(), name, &(m_outstandingLoadsAll[i]));
         name = String("outstandingPrefetchesAll") + "[" + itostr(i) + "]";
         registerStatsMetric("rob_timer", core->getId(), name, &(m_outstandingPrefetchesAll[i]));
      }


   }

   registerStatsMetric("rob_timer", core->getId(), "cyclesParallelismDenomSTT", &s_cycles_parallelism_denom);
   registerStatsMetric("rob_timer", core->getId(), "cyclesBlamedSTT", &s_total_cycles_blamed);
}

RobTimer::~RobTimer()
{
   for(Rob::iterator it = this->rob.begin(); it != this->rob.end(); ++it)
      it->free();
}

void RobTimer::RobEntry::init(DynamicMicroOp *_uop, UInt64 sequenceNumber)
{
   ready = SubsecondTime::MaxTime();
   readyMax = SubsecondTime::Zero();
   addressReady = SubsecondTime::MaxTime();
   addressReadyMax = SubsecondTime::Zero();
   issued = SubsecondTime::MaxTime();
   done = SubsecondTime::MaxTime();

   uop = _uop;
   uop->setSequenceNumber(sequenceNumber);

   addressProducers.clear();

   numInlineDependants = 0;
   vectorDependants = NULL;

   // We'll decouple taint tracking logic from rob entry.
   yrot = 0;
   isAccess = false;
   isTainted = false;
   cantIssueBecauseOfSpectre = false; // by default an issue can't issue not because of spectre
   spectreBoundStart = 0;
   numCyclesSpectreBound = 0;
   nstt_readyMax = 0;
   nstt_resultReady = 0;
   nstt_done = 0;
   nstt_rob_head_entry = UINT64_MAX;
   cycle_entered_rob_head = UINT64_MAX;
   accessorPC = 0;
   blameSegments.clear();
}

void RobTimer::RobEntry::free()
{
   delete uop;
   if (vectorDependants)
      delete vectorDependants;
}

void RobTimer::RobEntry::addDependant(RobTimer::RobEntry* dep)
{
   if (numInlineDependants < MAX_INLINE_DEPENDANTS)
   {
      inlineDependants[numInlineDependants++] = dep;
   }
   else
   {
      if (vectorDependants == NULL)
      {
         vectorDependants = new std::vector<RobEntry*>();
      }
      vectorDependants->push_back(dep);
   }
}

uint64_t RobTimer::RobEntry::getNumDependants() const
{
   return numInlineDependants + (vectorDependants ? vectorDependants->size() : 0);
}

RobTimer::RobEntry* RobTimer::RobEntry::getDependant(size_t idx) const
{
   if (idx < MAX_INLINE_DEPENDANTS)
   {
      LOG_ASSERT_ERROR(idx < numInlineDependants, "Invalid idx %d", idx);
      return inlineDependants[idx];
   }
   else
   {
      LOG_ASSERT_ERROR(idx - MAX_INLINE_DEPENDANTS < vectorDependants->size(), "Invalid idx %d", idx);
      return (*vectorDependants)[idx - MAX_INLINE_DEPENDANTS];
   }
}

RobTimer::RobEntry *RobTimer::findEntryBySequenceNumber(UInt64 sequenceNumber)
{
   // Assumption: MicroOps in the ROB are numbered sequentially, none of them are removed halfway
   UInt64 first = rob[0].uop->getSequenceNumber();
   UInt64 position = sequenceNumber - first;
   LOG_ASSERT_ERROR(position < rob.size(), "Sequence number %ld outside of ROB", sequenceNumber);
   RobEntry *entry = &rob[position];
   LOG_ASSERT_ERROR(entry->uop->getSequenceNumber() == sequenceNumber, "Sequence number %ld unexpectedly not at ROB position %ld", sequenceNumber, position);
   return entry;
}

/*
   This function may change when I implement some 
   proposed optimisations over stt.
*/
bool RobTimer::isAccess(DynamicMicroOp *uop){
   return uop->getMicroOp()->isLoad();
}

/*
Given a new rob entry let's taint it using
STT tainting rules. Accessors are marked as an accessor. 
Other instructions which depend on tainted older instructions or
older accessors are tainted. 
*/
void RobTimer::taint(RobEntry *ent){

   // //Check for tainted input registers
   DynamicMicroOp *duop = ent->uop;
   for(uint32_t i = 0; i < duop->getDependenciesLength(); i++){
      uint64_t prodseq = duop->getDependency(i);
      LOG_ASSERT_ERROR(prodseq < duop->getSequenceNumber(), "a producer must be older than a consumer.")
      RobEntry *prodEntry = findEntryBySequenceNumber(prodseq);
      if(prodEntry->isTainted || prodEntry->isAccess) {

         uint64_t prodYrot = prodEntry->isAccess ? prodEntry->uop->getSequenceNumber() : prodEntry->yrot;
         // we found a tainted input (producer output tainted)
         ent->isTainted = true;
         if(prodYrot > ent->yrot){
            ent->yrot = prodYrot;
            ent->accessorPC = prodEntry->isAccess ? prodEntry->uop->getMicroOp()->getInstruction()->getAddress()
                                                  : prodEntry->accessorPC;
         }
      }
   }
   
   //Check for access instructions
   if(isAccess(ent->uop)){
      ent->isAccess = true;
   }
}

boost::tuple<uint64_t,SubsecondTime> RobTimer::simulate(const std::vector<DynamicMicroOp*>& insts)
{
   uint64_t totalInsnExec = 0;
   SubsecondTime totalLat = SubsecondTime::Zero();

   for (std::vector<DynamicMicroOp*>::const_iterator it = insts.begin(); it != insts.end(); it++ )
   {
      if ((*it)->isSquashed())
      {
         delete *it;
         continue;
      }

      RobEntry *entry = &this->rob.next();
      entry->init(*it, nextSequenceNumber++);

      // Add = calculate dependencies, add yourself to list of depenants
      // If no dependants in window: set ready = now()
      uint64_t lowestValidSequenceNumber = this->rob.size() > 0 ? this->rob.front().uop->getSequenceNumber() : 0;
      if (entry->uop->getMicroOp()->isStore())
      {
         for(unsigned int i = 0; i < entry->uop->getMicroOp()->getAddressRegistersLength(); ++i)
         {
            dl::Decoder::decoder_reg reg = entry->uop->getMicroOp()->getAddressRegister(i);
            uint64_t addressProducer = this->registerDependencies->peekProducer(reg, lowestValidSequenceNumber);
            if (addressProducer != INVALID_SEQNR)
            {
               RobEntry *prodEntry = this->findEntryBySequenceNumber(addressProducer);
               if (prodEntry->done != SubsecondTime::MaxTime())
                  entry->addressReadyMax = std::max(entry->addressReadyMax, prodEntry->done);
               else
                  entry->addAddressProducer(addressProducer);
            }
         }
         if (entry->getNumAddressProducers() == 0)
            entry->addressReady = entry->addressReadyMax;
      }
      this->registerDependencies->setDependencies(*entry->uop, lowestValidSequenceNumber);
      this->memoryDependencies->setDependencies(*entry->uop, lowestValidSequenceNumber);

      if (m_store_to_load_forwarding && entry->uop->getMicroOp()->isLoad())
      {
         for(unsigned int i = 0; i < entry->uop->getDependenciesLength(); ++i)
         {
            RobEntry *prodEntry = this->findEntryBySequenceNumber(entry->uop->getDependency(i));
            // If we depend on a store
            if (prodEntry->uop->getMicroOp()->isStore())
            {
               // Remove dependency on the store (which won't execute until it reaches the front of the ROB)
               entry->uop->removeDependency(entry->uop->getDependency(i));

               // Add dependencies to the producers of the value being stored instead
               // Remark: one of these may be producing the store address, but because the store has to be
               //         disambiguated, it's correct to have the load depend on the address producers as well.
               for(unsigned int j = 0; j < prodEntry->uop->getDependenciesLength(); ++j)
                  entry->uop->addDependency(prodEntry->uop->getDependency(j));

               break;
            }
         }
      }

      // Add ourselves to the dependants list of the uops we depend on
      uint64_t minProducerDistance = UINT64_MAX;
      m_totalConsumers += 1 ;
      uint64_t deps_to_remove[8], num_dtr = 0;
      for(unsigned int i = 0; i < entry->uop->getDependenciesLength(); ++i)
      {
         RobEntry *prodEntry = this->findEntryBySequenceNumber(entry->uop->getDependency(i));
         minProducerDistance = std::min( minProducerDistance,  entry->uop->getSequenceNumber() - prodEntry->uop->getSequenceNumber() );
         if (prodEntry->done != SubsecondTime::MaxTime())
         {
            // If producer is already done (but hasn't reached writeback stage), remove it from our dependency list
            deps_to_remove[num_dtr++] = entry->uop->getDependency(i);
            if (spectre_mitigation == "STT" && prodEntry->done > entry->readyMax)
               entry->blameSegments = prodEntry->blameSegments;
            entry->readyMax = std::max(entry->readyMax, prodEntry->done);
            if(spectre_mitigation == "STT")
               entry->nstt_readyMax = std::max(entry->nstt_readyMax, prodEntry->nstt_done);
         }
         else
         {
            prodEntry->addDependant(entry);
         }
      }

      #ifdef DEBUG_PERCYCLE
      // Make sure we are in the dependant list of all of our address producers
      for(unsigned int i = 0; i < entry->getNumAddressProducers(); ++i)
      {
         if (rob.size() && entry->getAddressProducer(i) >= rob[0].uop->getSequenceNumber())
         {
            RobEntry *prodEntry = this->findEntryBySequenceNumber(entry->getAddressProducer(i));
            bool found = false;
            for(unsigned int j = 0; j < prodEntry->getNumDependants(); ++j)
               if (prodEntry->getDependant(j) == entry)
               {
                  found = true;
                  break;
               }
            LOG_ASSERT_ERROR(found == true, "Store %ld depends on %ld for address production, but is not in its dependants list",
                             entry->uop->getSequenceNumber(), prodEntry->uop->getSequenceNumber());
         }
      }
      #endif

      if (minProducerDistance != UINT64_MAX)
      {
         m_totalProducerInsDistance += minProducerDistance;
         // KENZO: not sure why the distance can be larger than the windowSize, but it happens...
         if (minProducerDistance >= m_producerInsDistance.size())
            minProducerDistance = m_producerInsDistance.size()-1;
         m_producerInsDistance[ minProducerDistance ]++ ;
      }
      else
      {
         // Not depending on any instruction in the rob
         m_producerInsDistance[ 0 ] += 1 ;
      }

      // taint before removing dependencies
      if(spectre_mitigation == "STT")
         taint(entry);

      // If there are any dependencies to be removed, do this after iterating over them (don't mess with the list we're reading)
      LOG_ASSERT_ERROR(num_dtr < sizeof(deps_to_remove)/sizeof(deps_to_remove[0]), "Have to remove more dependencies than I expected");
      for(uint64_t i = 0; i < num_dtr; ++i)
         entry->uop->removeDependency(deps_to_remove[i]);
      if (entry->uop->getDependenciesLength() == 0)
      {
         // We have no dependencies in the ROB: mark ourselves as ready
         entry->ready = entry->readyMax;
      }

      #ifdef DEBUG_PERCYCLE
         std::cout<<"** simulate: "<< entry->uop->getMicroOp()->toShortString(true) << std::endl << entry->uop->getMicroOp()->toString()<<std::endl;
      #endif

      m_uop_type_count[(*it)->getMicroOp()->getSubtype()]++;
      m_uops_total++;
      if ((*it)->getMicroOp()->isX87()) m_uops_x87++;
      if ((*it)->getMicroOp()->isPause()) m_uops_pause++;

      if (m_uops_total > 10000 && m_uops_x87 > m_uops_total / 20)
         LOG_PRINT_WARNING_ONCE("Significant fraction of x87 instructions encountered, accuracy will be low. Compile without -mno-sse2 -mno-sse3 to avoid.");
      
   }

#ifdef DEBUG_PERCYCLE
#ifdef STOP_PERCYCLE
   char a;
   std::cin >> a;
#endif
#endif
   while (true)
   {
      uint64_t instructionsExecuted;
      SubsecondTime latency;
      execute(instructionsExecuted, latency);
      totalInsnExec += instructionsExecuted;
      totalLat += latency;
      if (latency == SubsecondTime::Zero())
         break;
#ifdef DEBUG_PERCYCLE
#ifdef STOP_PERCYCLE
          std::cin >> a;
#endif
#endif
   }

   return boost::tuple<uint64_t,SubsecondTime>(totalInsnExec, totalLat);
}

void RobTimer::synchronize(SubsecondTime time)
{
   // NOTE: depending on how far we jumped ahead (usually a considerable amount),
   //       we may want to flush the ROB and reset other queues
   //printf("RobTimer::synchronize(%lu) %+ld\n", time, (int64_t)time-now);
   now.setElapsedTime(time);
}

SubsecondTime* RobTimer::findCpiComponent()
{
   // Determine the CPI component corresponding to the first non-committed instruction
   for(uint64_t i = 0; i < m_num_in_rob; ++i)
   {
      RobEntry *entry = &rob.at(i);
      DynamicMicroOp *uop = entry->uop;
      // Skip over completed instructions
      if (entry->done < now)
         continue;
      // This is the first instruction in the ROB which is still executing
      // Assume everyone is blocked on this one
      // Assign 100% of this cycle to this guy's CPI component
      if (uop->getMicroOp()->isSerializing() || uop->getMicroOp()->isMemBarrier())
         return &m_cpiSerialization;
      else if (uop->getMicroOp()->isLoad() || uop->getMicroOp()->isStore())
         return &m_cpiDataCache[uop->getDCacheHitWhere()];
      else
         return NULL;
   }
   // No instruction is currently executing
   return NULL;
}

SubsecondTime RobTimer::doDispatch(SubsecondTime **cpiComponent)
{
   SubsecondTime next_event = SubsecondTime::MaxTime();
   SubsecondTime *cpiFrontEnd = NULL;

   if (frontend_stalled_until <= now)
   {
      uint32_t instrs_dispatched = 0, uops_dispatched = 0;

      while(m_num_in_rob < windowSize)
      {
         LOG_ASSERT_ERROR(m_num_in_rob < rob.size(), "Expected sufficient uops for dispatching in pre-ROB buffer, but didn't find them");
         RobEntry *entry = &rob.at(m_num_in_rob);
         DynamicMicroOp &uop = *entry->uop;

         // Dispatch up to 4 instructions
         if (uops_dispatched == dispatchWidth)
            break;

         // This is actually in the decode stage, there's a buffer between decode and dispatch
         // so we shouldn't do this here.
         //// First instruction can be any size, but second and subsequent ones may only be single-uop
         //// So, if this is not the first instruction, break if the first uop is not also the last
         //if (instrs_dispatched > 0 && !uop.isLast())
         //   break;

         bool iCacheMiss = (uop.getICacheHitWhere() != HitWhere::L1I);
         if (iCacheMiss)
         {
            if (in_icache_miss)
            {
               // We just took the latency for this instruction, now dispatch it
               #ifdef DEBUG_PERCYCLE
                  std::cout<<"-- icache return"<<std::endl;
               #endif
               in_icache_miss = false;
            }
            else
            {
               #ifdef DEBUG_PERCYCLE
                  std::cout<<"-- icache miss("<<uop.getICacheLatency()<<")"<<std::endl;
               #endif
               frontend_stalled_until = now + uop.getICacheLatency();
               in_icache_miss = true;
               // Don't dispatch this instruction yet
               cpiFrontEnd = &m_cpiInstructionCache[uop.getICacheHitWhere()];
               break;
            }
         }

         if (m_rs_entries_used == rsEntries)
         {
            cpiFrontEnd = &m_cpiRSFull;
            break;
         }

         entry->dispatched = now;
         ++m_num_in_rob;
         ++m_rs_entries_used;

         // debug purposes
         if (const HintInstruction *hint = dynamic_cast<const HintInstruction*>(uop.getMicroOp()->getInstruction()))
         {
            if (hint->isStart())
               std::cout << "[HINT] core=" << m_core->getId() << " shint   start_address=0x" << std::hex << uop.getHintStartAddress()
                         << " size=0x" << uop.getHintSize() <<" serialising: " << uop.getMicroOp()->isSerializing() << std::dec << std::endl;
            else
               std::cout << "[HINT] core=" << m_core->getId() << " sunhint start_address=0x" << std::hex << uop.getHintStartAddress()
                         <<" serialising: " << uop.getMicroOp()->isSerializing() << std::dec << std::endl;
         }

         if(m_num_in_rob == 1 && spectre_mitigation == "STT"){
            markHead(); //mark head if dispatched into head.
         }

         uops_dispatched++;
         if (uop.isLast())
            instrs_dispatched++;

         // If uop is already ready, we may need to issue it in the following cycle
         entry->ready = std::max(entry->ready, (now + 1ul).getElapsedTime());
         if(spectre_mitigation == "STT")
            entry->nstt_readyMax = std::max(entry->nstt_readyMax, SubsecondTime::divideRounded(now + 1ul, now.getPeriod()));
         next_event = std::min(next_event, entry->ready);

         #ifdef DEBUG_PERCYCLE
            std::cout<<"DISPATCH "<<entry->uop->getMicroOp()->toShortString()<<std::endl;
         #endif

         #ifdef ASSERT_SKIP
            LOG_ASSERT_ERROR(will_skip == false, "Cycle would have been skipped but stuff happened");
         #endif

         // Mispredicted branch
         if (uop.getMicroOp()->isBranch() && uop.isBranchMispredicted())
         {
            frontend_stalled_until = SubsecondTime::MaxTime();
            #ifdef DEBUG_PERCYCLE
               std::cout<<"-- branch mispredict"<<std::endl;
            #endif
            cpiFrontEnd = &m_cpiBranchPredictor;
            break;
         }
      }

      m_cpiCurrentFrontEndStall = cpiFrontEnd;
   }
   else
   {
      // Front-end is still stalled: re-use last CPI component
      cpiFrontEnd = m_cpiCurrentFrontEndStall;
   }


   // Find CPI component corresponding to the first executing instruction
   SubsecondTime *cpiRobHead = findCpiComponent();

   if (cpiFrontEnd)
   {
      // Front-end is stalled
      if (cpiRobHead)
      {
         // Have memory/serialization components take precendence over front-end stalls
         *cpiComponent = cpiRobHead;
      }
      else
      {
         *cpiComponent = cpiFrontEnd;
      }
   }
   else if (m_num_in_rob == windowSize)
   {
      *cpiComponent = cpiRobHead ? cpiRobHead : &m_cpiBase;
   }
   else
   {
      *cpiComponent = &m_cpiBase;
   }


   if (m_num_in_rob == windowSize)
      return next_event; // front-end is effectively stalled so wait for another event
   else
      return std::min(frontend_stalled_until, next_event);
}

/* 
Check for store-to-load forwarding. TODO document this more in depth
*/
RobTimer::RobEntry *RobTimer::getYoungestOlderMatchingSpeculativeStore(uint64_t idx, UInt64 addr){
   if(idx == 0) return nullptr;
   for(int i = idx - 1; i >= 0; i--){
      RobEntry *e = &rob.at(i);
      //we don't consider 
      if((UInt32) i < vp) return nullptr;
      if(e->uop->getMicroOp()->isStore() && e->uop->getAddress().address == addr)
         return e;
   }
   return nullptr;
}

void RobTimer::issueInstruction(uint64_t idx, SubsecondTime &next_event)
{
   RobEntry *entry = &rob[idx];
   DynamicMicroOp &uop = *entry->uop;

   if ((uop.getMicroOp()->isLoad() || uop.getMicroOp()->isStore())
      && uop.getDCacheHitWhere() == HitWhere::UNKNOWN)
   {
      MemoryResult res = m_core->accessMemory(
         Core::NONE,
         uop.getMicroOp()->isLoad() ? Core::READ : Core::WRITE,
         uop.getAddress().address,
         NULL,
         uop.getMicroOp()->getMemoryAccessSize(),
         Core::MEM_MODELED_RETURN,
         uop.getMicroOp()->getInstruction() ? uop.getMicroOp()->getInstruction()->getAddress() : static_cast<uint64_t>(NULL),
         now.getElapsedTime()
      );
      uint64_t latency = SubsecondTime::divideRounded(res.latency, now.getPeriod());

      uop.setExecLatency(uop.getExecLatency() + latency); // execlatency already contains bypass latency
      uop.setDCacheHitWhere(res.hit_where);
   }

   if (uop.getMicroOp()->isLoad())
   {
      load_queue.getCompletionTime(now, uop.getExecLatency() * now.getPeriod(), uop.getAddress().address);
   }
   else if (uop.getMicroOp()->isStore())
   {
      store_queue.getCompletionTime(now, uop.getExecLatency() * now.getPeriod(), uop.getAddress().address);
   }

   ComponentTime cycle_depend = now + uop.getExecLatency();        // When result is available for dependent instructions
   SubsecondTime cycle_done = cycle_depend + 1ul;                  // When the instruction can be committed

   if (uop.getMicroOp()->isLoad())
   {
      m_loads_count++;
      m_loads_latency += uop.getExecLatency() * now.getPeriod();
   }
   else if (uop.getMicroOp()->isStore())
   {
      m_stores_count++;
      m_stores_latency += uop.getExecLatency() * now.getPeriod();
   }

   if (uop.getMicroOp()->isStore())
   {
      last_store_done = std::max(last_store_done, cycle_done);
      cycle_depend = now + 1ul;                          // For stores, forward the result immediately
      // Stores can be removed from the ROB once they're issued to the memory hierarchy
      // Dependent operations such as SFENCE and synchronization instructions need to wait until last_store_done
      cycle_done = now + 1ul;

      LOG_ASSERT_ERROR(entry->addressReady <= entry->ready, "%ld: Store address cannot be ready (%ld) later than the whole uop is (%ld)",
                       entry->uop->getSequenceNumber(), entry->addressReady.getPS(), entry->ready.getPS());
   }

   if (m_rob_contention)
      m_rob_contention->doIssue(uop);

   entry->issued = now;
   entry->cantIssueBecauseOfSpectre = false;
   entry->done = cycle_done;

   if(spectre_mitigation == "STT"){
      UInt64 actualReady = SubsecondTime::divideRounded(entry->ready, now.getPeriod());
      LOG_ASSERT_ERROR(entry->nstt_readyMax <= actualReady, "actual ready time should be greater or equal to nstt_readyMax");
      UInt64 inheritedSTT = actualReady - entry->nstt_readyMax;

      if(entry->numCyclesSpectreBound > 0){
         // then this is a transmitter
         entry->blameSegments.push_back(
            {
               entry->uop->getMicroOp()->getInstruction()->getAddress(),
               entry->accessorPC,
               entry->numCyclesSpectreBound
            }
         );
      }

      UInt64 totalSTT = inheritedSTT + entry->numCyclesSpectreBound;
      entry->nstt_resultReady = SubsecondTime::divideRounded(cycle_depend.getElapsedTime(), now.getPeriod()) - totalSTT;
      entry->nstt_done = SubsecondTime::divideRounded(cycle_done, now.getPeriod()) - totalSTT;
   }

   next_event = std::min(next_event, entry->done);

   --m_rs_entries_used;

   #ifdef DEBUG_PERCYCLE
      std::cout<<"ISSUE    "<<entry->uop->getMicroOp()->toShortString()<<"   latency="<<uop.getExecLatency()<<std::endl;
   #endif

   for(size_t idx = 0; idx < entry->getNumDependants(); ++idx)
   {
      RobEntry *depEntry = entry->getDependant(idx);
      LOG_ASSERT_ERROR(depEntry->uop->getDependenciesLength()> 0, "??");

      SubsecondTime producerReady = cycle_depend.getElapsedTime();

      // BEFORE changing readyMax, check whether this producer
      // is the one making the dependent instruction actually ready latest.
      if (spectre_mitigation == "STT" && producerReady > depEntry->readyMax)
         depEntry->blameSegments = entry->blameSegments;

      // Actual readiness
      depEntry->readyMax = std::max(depEntry->readyMax, producerReady);

      if (spectre_mitigation == "STT"){
         depEntry->nstt_readyMax = std::max(depEntry->nstt_readyMax,entry->nstt_resultReady);
      }

      depEntry->uop->removeDependency(uop.getSequenceNumber());

      // If all dependencies are resolved, mark the uop ready
      if (depEntry->uop->getDependenciesLength() == 0)
      {
         depEntry->ready = depEntry->readyMax;
         //std::cout<<"    ready @ "<<depEntry->ready<<std::endl;
      }

      // For stores, check if their address has been produced
      if (depEntry->uop->getMicroOp()->isStore() && depEntry->addressReady == SubsecondTime::MaxTime())
      {
         bool ready = true;
         for(unsigned int i = 0; i < depEntry->getNumAddressProducers(); ++i)
         {
            uint64_t addressProducer = depEntry->getAddressProducer(i);
            RobEntry *prodEntry = addressProducer >= this->rob.front().uop->getSequenceNumber()
                                ? this->findEntryBySequenceNumber(addressProducer) : NULL;

            if (prodEntry == entry)
            {
               // The instruction we just executed is producing an address. Update the store's addressReadyMax
               depEntry->addressReadyMax = std::max(depEntry->addressReadyMax, cycle_depend.getElapsedTime());
            }

            if (prodEntry && prodEntry->done == SubsecondTime::MaxTime())
            {
               // An address producer has not yet been issued: address remains not ready
               ready = false;
            }
         }

         if (ready)
         {
            // We did not find any address producing instructions that have not yet been issued.
            // Store address will be ready at addressReadyMax
            depEntry->addressReady = depEntry->addressReadyMax;
         }
      }
   }

   // After issuing a mispredicted branch: allow the ROB to refill after flushing the pipeline
   if (uop.getMicroOp()->isBranch() && uop.isBranchMispredicted())
   {
      frontend_stalled_until = now + (misprediction_penalty - 2); // The frontend needs to start 2 cycles earlier to get a total penalty of <misprediction_penalty>
      #ifdef DEBUG_PERCYCLE
         std::cout<<"-- branch resolve"<<std::endl;
      #endif
   }
}

/**
* Check whether a load is no longer speculative.
*/
bool RobTimer::isVisible(uint64_t instIndex){
   if(vp == m_num_in_rob) return true; 
   assert(vp < m_num_in_rob);
   return instIndex < vp;
}

/*
Returns whether a uop is an arithmetic instruction with data-dependent timing.

The authors of STT never specified which x86 instructions are considered timing-dependant, and it also depends on
uarch. For sake of simplicity, we will consider floating point multiplications, divisions, addions and subtractions 
along with integer divisions as data-dependant arithmetic. 
*/
bool isTimingArithmetic(const MicroOp *mop){
   return mop->isDiv() || mop->getSubtype() == MicroOp::UOP_SUBTYPE_FP_MULDIV || mop->getSubtype() == MicroOp::UOP_SUBTYPE_FP_ADDSUB;
}

/*
Given an index into the ROB, classify the entry as whether it is a transmitter.
*/
bool RobTimer::isTransmitter(uint64_t instIndex){
   RobEntry *e = &rob.at(instIndex);
   if(!e->isTainted) return false; // transmitters are tainted.
   const MicroOp *mop = e->uop->getMicroOp();

   if(blockExplicitLoads && mop->isLoad()) return true;
   if(blockExplicitTimingArithmetic && isTimingArithmetic(mop)) return true;
   if(blockImplicitBranches && mop->isBranch()) return true;
   return false;
   
}

SubsecondTime RobTimer::doIssue()
{
   uint64_t num_issued = 0;
   SubsecondTime next_event = SubsecondTime::MaxTime();
   bool head_of_queue = true, no_more_load = false, no_more_store = false, have_unresolved_store = false;

   if (m_rob_contention)
      m_rob_contention->initCycle(now);

   uint64_t i;
   for(i = 0; i < m_num_in_rob; ++i)
   {
      RobEntry *entry = &rob.at(i);
      DynamicMicroOp *uop = entry->uop;
      bool wasSpectreBound = entry->cantIssueBecauseOfSpectre;
      entry->cantIssueBecauseOfSpectre = false;

      if (entry->done != SubsecondTime::MaxTime())
      {
         next_event = std::min(next_event, entry->done);
         continue;                     // already done
      }

      next_event = std::min(next_event, entry->ready);


      // See if we can issue this instruction

      bool canIssue = false;

      if (entry->ready > now)
         canIssue = false;          // blocked by dependency

      else if ((no_more_load && uop->getMicroOp()->isLoad()) || (no_more_store && uop->getMicroOp()->isStore()))
         canIssue = false;          // blocked by mfence

      else if (uop->getMicroOp()->isSerializing())
      {
         if (head_of_queue && last_store_done <= now)
            canIssue = true;
         else
            break;
      }

      else if (uop->getMicroOp()->isMemBarrier())
      {
         if (head_of_queue && last_store_done <= now)
            canIssue = true;
         else
            // Don't issue any memory operations following a memory barrier
            no_more_load = no_more_store = true;
            // FIXME: L/SFENCE
      }

      else if (!m_rob_contention && num_issued == dispatchWidth)
         canIssue = false;          // no issue contention: issue width == dispatch width

      else if (uop->getMicroOp()->isLoad() && !load_queue.hasFreeSlot(now))
         canIssue = false;          // load queue full

      else if (uop->getMicroOp()->isLoad() && m_no_address_disambiguation && have_unresolved_store)
         canIssue = false;          // preceding store with unknown address

      else if (uop->getMicroOp()->isStore() && (!head_of_queue || !store_queue.hasFreeSlot(now)))
         canIssue = false;          // store queue full
      
      // Disable loads from executing unless it is visible. (DelayExecute)
      else if (spectre_mitigation == "DelayExecute" && uop->getMicroOp()->isLoad() && !isVisible(i)){
         canIssue = false;
         entry->cantIssueBecauseOfSpectre = true;
         if (!wasSpectreBound)
            entry->spectreBoundStart = now.getCycleCount();
      }

      /*
      * This section implements STT's transmit instruction blocker.
      */
      else if(spectre_mitigation == "STT"){

         bool t = isTransmitter(i); 
         if(t){
            UInt64 yrot = entry->yrot;
            // RobEntry *accessor = findEntryBySequenceNumber(yrot);
            LOG_ASSERT_ERROR(vp < m_num_in_rob,  "A tainted transmitter exists but all instructions are visible");
            LOG_ASSERT_ERROR(yrot >= rob.at(vp).uop->getSequenceNumber(), "If a transmitter is tainted, accessor must be younger than VP, which implies accessor is speculative.");
            canIssue = false;
            entry->cantIssueBecauseOfSpectre = true;
            if (!wasSpectreBound)
               entry->spectreBoundStart = now.getCycleCount();
            
         }else goto CAN_ISSUE;
      }

      else {
         CAN_ISSUE:
            canIssue = true;// issue!
      }

      // canIssue already marks issue ports as in use, so do this one last
      if (canIssue && m_rob_contention && ! m_rob_contention->tryIssue(*uop)){
         canIssue = false;          // blocked by structural hazard
         entry->cantIssueBecauseOfSpectre = false; //blocked loads due to spectre couldn't have issued anyway
      }

      // Instruction is no longer spectre bound, accumulate cycles spent spectre bound
      if(wasSpectreBound && !entry->cantIssueBecauseOfSpectre){
         entry->numCyclesSpectreBound += (now.getCycleCount() - entry->spectreBoundStart);
      }

      if (canIssue)
      {
         num_issued++;
         issueInstruction(i, next_event);

         // Calculate memory-level parallelism (MLP) for long-latency loads (but ignore overlapped misses)
         if (uop->getMicroOp()->isLoad() && uop->isLongLatencyLoad() && uop->getDCacheHitWhere() != HitWhere::L1_OWN)
         {
            if (m_lastAccountedMemoryCycle < now) m_lastAccountedMemoryCycle = now;

            SubsecondTime done = std::max( now.getElapsedTime(), entry->done);
            // Ins will be outstanding for until it is done. By account beforehand I don't need to
            // worry about fast-forwarding simulations
            m_outstandingLongLatencyInsns += (done - now);

            // Only account for the cycles that have not yet been accounted for by other long
            // latency misses (don't account cycles twice).
            if ( done > m_lastAccountedMemoryCycle )
            {
               m_outstandingLongLatencyCycles += done - m_lastAccountedMemoryCycle;
               m_lastAccountedMemoryCycle = done;
            }

            #ifdef ASSERT_SKIP
            LOG_ASSERT_ERROR( m_outstandingLongLatencyInsns >= m_outstandingLongLatencyCycles, "MLP calculation is wrong: MLP cannot be < 1!"  );
            #endif
         }


         #ifdef ASSERT_SKIP
            LOG_ASSERT_ERROR(will_skip == false, "Cycle would have been skipped but stuff happened");
         #endif
      }
      else
      {
         head_of_queue = false;     // Subsequent instructions are not at the head of the ROB

         if (uop->getMicroOp()->isStore() && entry->addressReady > now)
            have_unresolved_store = true;

         if (inorder)
            // In-order: only issue from head of the ROB
            break;
      }


      if (m_rob_contention)
      {
         if (m_rob_contention->noMore())
            break;
      }
      else
      {
         if (num_issued == dispatchWidth)
            break;
      }
   }

   if(spectre_mitigation == "STT")
      for(; i < m_num_in_rob; i++){
         RobEntry *e = &rob.at(i);
         if(e->cantIssueBecauseOfSpectre){
            e->cantIssueBecauseOfSpectre = false;
            e->numCyclesSpectreBound += (now.getCycleCount() - e->spectreBoundStart);
         }
      }

   return next_event;
}

/**
* This function is used to set the cycle in which the instruction in the head of the rob
* arrived at the head. 
*/
void RobTimer::markHead(){
   LOG_ASSERT_ERROR(spectre_mitigation == "STT", "markHead is called when STT is disabled");
// track instructions period in rob head
   if(m_num_in_rob > 0){
      RobEntry *head = &rob.at(0);
      LOG_ASSERT_ERROR(head->cycle_entered_rob_head == UINT64_MAX, "a new dynamic instruction moved to the head of rob, but cycle entered head is already defined.");
      head->cycle_entered_rob_head = now.getCycleCount();
      UInt64 dispatch = SubsecondTime::divideRounded(head->dispatched, now.getPeriod());
      if (head->nstt_rob_head_entry == UINT64_MAX)
         head->nstt_rob_head_entry = dispatch;
      else
         head->nstt_rob_head_entry = std::max(dispatch, head->nstt_rob_head_entry);
   }
}

/**
* This function is used to accumulate STT instruction blame by analysing the
* instruction in the head of the rob.
*/
void RobTimer::accountHead(){
   LOG_ASSERT_ERROR(spectre_mitigation == "STT", "accountHead is called when STT is disabled");
   RobEntry *head = &rob.at(0);
   UInt64 done = SubsecondTime::divideRounded(head->done, now.getPeriod());

   // actual and hypothetical (no stt) amount of time spent in the head.
   UInt64 actualHeadWait = done > head->cycle_entered_rob_head ? done - head->cycle_entered_rob_head : 0;
   UInt64 nsttHeadWait = head->nstt_done > head->nstt_rob_head_entry ? head->nstt_done - head->nstt_rob_head_entry : 0;

   // cycles lost calculated using head waits
   UInt64 cyclesLost = actualHeadWait > nsttHeadWait ? actualHeadWait - nsttHeadWait : 0;
   hideBlameSegments(head->blameSegments, cyclesLost);
   for (const auto &s : head->blameSegments){
      s_transmitter_blame[s.transmitterPC] += s.cycles;
      s_accessor_blame[s.accessorPC] += s.cycles;
      s_total_cycles_blamed += s.cycles;
   }
}

/**
* Blame segments of an instruction can be hidden by the ROB head, either partially or in
* whole. This helper trims blame segments so that only exposed segments are in the vector. 
*/
void RobTimer::hideBlameSegments(std::vector<STTBlameSegment>& segments, UInt64 keep)
{
    UInt64 total = 0;
    for (const auto &s : segments)
        total += s.cycles;

    LOG_ASSERT_ERROR(keep <= total,"Cannot retain more STT blame than exists");

    UInt64 drop = total - keep;

    while (drop > 0 && !segments.empty()) {
        if (drop >= segments.front().cycles) {
            drop -= segments.front().cycles;
            segments.erase(segments.begin());
        } else {
            segments.front().cycles -= drop;
            drop = 0;
        }
    }
}

SubsecondTime RobTimer::doCommit(uint64_t& instructionsExecuted)
{
   uint64_t num_committed = 0;

   while(rob.size() && (rob.front().done <= now))
   {
      RobEntry *entry = &rob.front();
      // std::cout<<"COMMIT   "<<entry->uop->getSequenceNumber()<<std::endl;

      #ifdef DEBUG_PERCYCLE
         std::cout<<"COMMIT   "<<entry->uop->getMicroOp()->toShortString()<<std::endl;
      #endif

      // Send instructions to loop tracer, in-order, once we know their issue time
      InstructionTracer::uop_times_t times = {
         entry->dispatched,
         entry->issued,
         entry->done,
         now
      };
      m_core->getPerformanceModel()->traceInstruction(entry->uop, &times);

      if (entry->uop->isLast())
         instructionsExecuted++;

      if(spectre_mitigation == "STT")
         accountHead();

      if (spectre_mitigation == "STT") {
         UInt64 candidate = std::max(entry->nstt_done, entry->nstt_rob_head_entry);
         UInt64 nstt_commit;

         if (!nstt_commit_initialized || candidate > nstt_last_commit_cycle) {
            nstt_commit = candidate;
            nstt_commits_this_cycle = 1;
            nstt_commit_initialized = true;
         }
         else if (nstt_commits_this_cycle < commitWidth) {
            nstt_commit = nstt_last_commit_cycle;
            nstt_commits_this_cycle++;
         }
         else {
            nstt_commit = nstt_last_commit_cycle + 1;
            nstt_commits_this_cycle = 1;
         }

         nstt_last_commit_cycle = nstt_commit;

         if (m_num_in_rob > 1) {
            RobEntry *next = &rob.at(1);
            UInt64 next_dispatch = SubsecondTime::divideRounded(next->dispatched, now.getPeriod());
            next->nstt_rob_head_entry = std::max(next_dispatch, nstt_commit);
         }
      }

      entry->free();
      rob.pop();
      m_num_in_rob--;

      if(spectre_mitigation == "STT")
         markHead();

      #ifdef ASSERT_SKIP
         LOG_ASSERT_ERROR(will_skip == false, "Cycle would have been skipped but stuff happened");
      #endif

      ++num_committed;
      if (num_committed == commitWidth)
         break;
   }

   if (rob.size())
      return rob.front().done;
   else
      return SubsecondTime::MaxTime();
}

/*
* Predicate that tells whether an instruction is visible under the spectre
* security model. 
*/
bool RobTimer::spectreVpModelInstructionPredicate(RobEntry *ent){
   const DynamicMicroOp *duop = ent->uop;
   const MicroOp *uop = duop->getMicroOp();
   return uop->isBranch() && ent->done > now;
}

/*
* TODO (out of this project's coverage): Predicate that tells whether an instruction is visible under the spectre
* futuristic model. Need to consider anything that causes pipeline flushes, such as exceptions, not only control
* flow instructions.
*/
bool RobTimer::futuristicVpModelInstructionPredicate(RobEntry *ent){
   return spectreVpModelInstructionPredicate(ent);
}




/*
* Updates visibility point, assuming the current vp pointer
* points to a valid older or equal entry in the rob as the new
* vp.
*/
void RobTimer::updateVisibilityPoint(){
   vp = 0;
   while(vp < m_num_in_rob && !spectreVpModelInstructionPredicate(&rob.at(vp))){      
      vp++;
   }
}

/*
After updating visibility point we are going to untaint. This is done
by looping through the ROB and untainting any instructions whose yrot
is past the visibility point. 
*/
void RobTimer::untaint(){

   //check this first because rob.at(vp) can be unsafe or incorrect
   if (vp == m_num_in_rob) {
      for (uint32_t i = 0; i < m_num_in_rob; ++i) {
         rob.at(i).isTainted = false;
      }
      return;
   }

   for(uint32_t i = 0; i < m_num_in_rob; ++i){
      RobEntry *ent = &rob.at(i); 

      if(!ent->isTainted)
         continue;
      
      uint64_t vp_seq = rob.at(vp).uop->getSequenceNumber();
      if(ent->yrot < vp_seq){
         ent->isTainted = false; //can leave yrot undefined
      }
   }
}

void RobTimer::execute(uint64_t& instructionsExecuted, SubsecondTime& latency)
{
   latency = SubsecondTime::Zero();
   instructionsExecuted = 0;
   SubsecondTime *cpiComponent = NULL;

   #ifdef DEBUG_PERCYCLE
      std::cout<<std::endl;
      std::cout<<"Running cycle "<<SubsecondTime::divideRounded(now, now.getPeriod())<<std::endl;
   #endif


   // If frontend not stalled
   if (frontend_stalled_until <= now)
   {
      if (rob.size() < m_num_in_rob + 2*dispatchWidth)
      {
         // We don't have enough instructions to dispatch <dispatchWidth> new ones. Ask for more before doing anything this cycle.
         return;
      }
   }


   // Model dispatch, issue and commit stages
   // Decode stage is not modeled, assumes the decoders can keep up with (up to) dispatchWidth uops per cycle

   SubsecondTime next_dispatch = doDispatch(&cpiComponent);
   updateVisibilityPoint();

   if(spectre_mitigation == "STT"){
      untaint();
   }
   
   if(doPrintRob) {
      printRobSTT();
   }

   SubsecondTime next_issue    = doIssue();
   SubsecondTime next_commit   = doCommit(instructionsExecuted);


   #ifdef DEBUG_PERCYCLE
      #ifdef ASSERT_SKIP
         if (! will_skip)
         {
      #endif
         printRob();
      #ifdef ASSERT_SKIP
         }
      #endif
   #endif


   #ifdef DEBUG_PERCYCLE
      std::cout<<"Next event: D("<<SubsecondTime::divideRounded(next_dispatch, now.getPeriod())<<") I("<<SubsecondTime::divideRounded(next_issue, now.getPeriod())<<") C("<<SubsecondTime::divideRounded(next_commit, now.getPeriod())<<")"<<std::endl;
   #endif
   SubsecondTime next_event = std::min(next_dispatch, std::min(next_issue, next_commit));
   SubsecondTime skip;
   if (next_event != SubsecondTime::MaxTime() && next_event > now + 1ul)
   {
      #ifdef DEBUG_PERCYCLE
         std::cout<<"++ Skip "<<SubsecondTime::divideRounded(next_event - now, now.getPeriod())<<std::endl;
      #endif
      will_skip = true;
      skip = next_event - now;
   }
   else
   {
      will_skip = false;
      skip = now.getPeriod();
   }

   #ifdef ASSERT_SKIP
      now += now.getPeriod();
      latency += now.getPeriod();
      if (will_skip)
         time_skipped += now.getPeriod();
   #else
      now += skip;
      latency += skip;
      if (skip > now.getPeriod())
         time_skipped += skip - now.getPeriod();
   #endif

   if (m_mlp_histogram) {
      m_intervalsSinceLastCount++;
      m_timeSinceLastCount += skip;

      if (m_intervalsSinceLastCount >= m_mlp_count_interval) {
         countOutstandingMemop(m_timeSinceLastCount);
         m_intervalsSinceLastCount = 0;
         m_timeSinceLastCount = SubsecondTime::Zero();
      }
   }

   if(spectre_mitigation == "STT"){
      accountSTTParallelism(skip);
   }


   LOG_ASSERT_ERROR(cpiComponent != NULL, "We expected cpiComponent to be set by doDispatch, but it wasn't");
   *cpiComponent += latency;
}

void RobTimer::accountSTTParallelism(SubsecondTime time)
{
   UInt64 cycles = SubsecondTime::divideRounded(time, now.getPeriod());
   if (cycles == 0) return;

   s_cycles_parallelism_denom += cycles;

   for (uint32_t i = 0; i < m_num_in_rob; ++i)
   {
      RobEntry *e = &rob.at(i);
      if (!e->cantIssueBecauseOfSpectre) continue;
      s_transmitter_parallelism[e->uop->getMicroOp()->getInstruction()->getAddress()] += cycles;
      s_accessor_parallelism[e->accessorPC] += cycles;
   }
}

/*
* Instantaneous MLP computation. Original source: https://github.com/Tridecatrix/mlp-stacks-sniper
*/
void RobTimer::countOutstandingMemop(SubsecondTime time)
{
   LOG_PRINT("CountOutstandingMemop called; current interval is %jd - %jd",(now.getElapsedTime() - time).getFS(), (now.getElapsedTime()).getFS());
   LOG_PRINT("Skip time is %jd", time.getFS());

   UInt64 counts[MLPMemoryLevels::NUM_MEMLEVELS] = {0}, total = 0;

   for(unsigned int i = 0; i < m_num_in_rob; ++i)
   {
      RobEntry *e = &rob.at(i);
      if (e->uop->getMicroOp()->isLoad()) {
         if (e->done != SubsecondTime::MaxTime() && e->done > now) {
            // LOG_PRINT("count load issued");
            HitWhere::where_t hitwhere = e->uop->getDCacheHitWhere();
            MLPMemoryLevels::memlevel_t memlevel = HitWhereToMemLevel(hitwhere);

            if (memlevel != MLPMemoryLevels::IGNORE) {
               for (unsigned int level = MLPMemoryLevels::L1; level <= memlevel; ++level) {
                  if (MemLevelIsValid((MLPMemoryLevels::memlevel_t) level)) ++counts[level];
               }
               
               ++total;
            }
         } else if (now >= e->dispatched && now < e->ready) {
            ++counts[MLPMemoryLevels::DEPENDENCY_BOUND];
         } else if (now >= e->ready && now < e->issued) {
            //here we count additional spectre speculative mlp
            if(e->cantIssueBecauseOfSpectre)
               ++counts[MLPMemoryLevels::SPECTRE_BOUND];
            else
               ++counts[MLPMemoryLevels::STRUCTURAL_BOUND];
         }
      }
   }

   // account prefetches; prefetches that overlap fully with the interval being simulated are directly added to counts, 
   // while prefetches that only overlap partially are added to partial_ps to be dealt with seperately
   UInt64 p_counts[MLPMemoryLevels::NUM_MEMLEVELS] = {0}, p_total = 0;
   std::list<MLPPrefetchStats*> *partial_ps = new std::list<MLPPrefetchStats*>();

   SubsecondTime current_interval_start = now.getElapsedTime() - time;
   SubsecondTime current_interval_end = now.getElapsedTime();

   LOG_PRINT("Number of pending prefetches: %i", prefetchesLog.size());

   // iterate through prefetches currently pending to be processed
   for (std::list<MLPPrefetchStats*>::iterator it = prefetchesLog.begin();
        it != prefetchesLog.end();
        it++) {
      MLPPrefetchStats *prefetch = *it;

      // prefetch already ended earlier, no longer needs to be considered
      if (prefetch->end_time < current_interval_start) {
         LOG_PRINT("Prefetch %jd-%jd has ended; removing", prefetch->start_time.getFS(), prefetch->end_time.getFS());
         prefetchesLog.erase(it++);
         delete prefetch;
      }

      // prefetch completely overlaps this interval
      else if (prefetch->start_time <= current_interval_start
               && prefetch->end_time >= current_interval_end) {
         LOG_PRINT("Prefetch %jd-%jd completely overlaps with interval; adding. Levels %s-%s", prefetch->start_time.getFS(), prefetch->end_time.getFS(), MemLevelString(prefetch->start_level), MemLevelString(prefetch->end_level));
         for (unsigned int level = prefetch->start_level + 1; // NOTE: add 1 because MLP is about accesses TO a level,
                                                              // and prefetches from a level first access the NEXT level
              level <= prefetch->end_level;
              ++level) {
            if (MemLevelIsValid((MLPMemoryLevels::memlevel_t) level)) p_counts[level]++;
         }
         p_total++;
      }

      // prefetch partially overlaps this interval
      else if (prefetch->start_time < current_interval_end
               && prefetch->end_time > current_interval_start) {
         LOG_PRINT("Prefetch %jd-%jd overlaps partially with interval. Levels %s-%s", prefetch->start_time.getFS(), prefetch->end_time.getFS(), MemLevelString(prefetch->start_level), MemLevelString(prefetch->end_level));
         partial_ps->push_back(prefetch);
      }
   }

   // normal loads
   for(unsigned int h = 0; h < MLPMemoryLevels::NUM_MEMLEVELS; ++h) {
      if (counts[h] > 0) {
         LOG_PRINT("COUNTING AT LEVEL %i WITH COUNT %i; ADDING TO ADDRESS %p", h, counts[h], m_outstandingLoads[h]);
         LOG_PRINT("PREV COUNT WAS %jd", m_outstandingLoads[h][counts[h] >= MAX_OUTSTANDING ? MAX_OUTSTANDING-1 : counts[h]].getFS());
         m_outstandingLoads[h][counts[h] >= MAX_OUTSTANDING ? MAX_OUTSTANDING-1 : counts[h]] += time;
      }
   }
   if (total > 0) {
      LOG_PRINT("Counted %i total loads", total);
      m_outstandingLoadsAll[total >= MAX_OUTSTANDING ? MAX_OUTSTANDING-1 : total] += time;
   }

   if (partial_ps->size() == 0) {
      // basic prefetch accounting
      for(unsigned int h = 0; h < MLPMemoryLevels::NUM_MEMLEVELS; ++h) {
         if (p_counts[h] > 0) {
            LOG_PRINT("Counted %i complete prefetches at level %s", p_counts[h], MemLevelString((MLPMemoryLevels::memlevel_t)h));
            m_outstandingPrefetches[h][p_counts[h] >= MAX_OUTSTANDING ? MAX_OUTSTANDING-1 : p_counts[h]] += time;
         }
         
         if (counts[h] > 0 || p_counts[h] > 0) {
            m_timeAtLeastOneAccessOutstanding[h] += time;
         }
      }

      if (p_total > 0) {
         LOG_PRINT("Counted %i total prefetches", p_total);
         m_outstandingPrefetchesAll[p_total >= MAX_OUTSTANDING ? MAX_OUTSTANDING-1 : p_total] += time;
      }

      if (total > 0 || p_total > 0) {
         m_timeAtLeastOneAccessOutstandingAll += time;
         LOG_PRINT("Added time %jd to time at least one access outstanding (new value %jd)", 
                   time.getFS(), m_timeAtLeastOneAccessOutstandingAll.getFS());
      }
   } else {
      LOG_PRINT("Must account for partial prefetches (of which there are %i)", partial_ps->size());

      // including partial prefetches; divide this time interval into sub-intervals and account each one individually.
      std::list<SubsecondTime> *ts = getMLPAccountingSubIntervals(partial_ps, current_interval_start, current_interval_end);

      std::list<SubsecondTime>::iterator prev = ts->begin();
      for (std::list<SubsecondTime>::iterator it = next(ts->begin(), 1); it != ts->end(); it++) {
         SubsecondTime subint_begin = *prev;
         SubsecondTime subint_end = *it;
         SubsecondTime subint_time = subint_end - subint_begin;

         LOG_PRINT("Counting subinterval %jd-%jd of length %jd", subint_begin.getFS(), subint_end.getFS(), subint_time.getFS());

         for(unsigned int h = 0; h < MLPMemoryLevels::NUM_MEMLEVELS; ++h) {
            if (MemLevelIsValid((MLPMemoryLevels::memlevel_t)h)) {
               unsigned int subint_p_count = p_counts[h] + countPartialPrefetchesForSubinterval(partial_ps, subint_begin, subint_end, (MLPMemoryLevels::memlevel_t)h);
               if (subint_p_count > 0) {
                  LOG_PRINT("Counted %i prefetches over level %s for this subinterval", subint_p_count, MemLevelString((MLPMemoryLevels::memlevel_t)h));
                  m_outstandingPrefetches[h][subint_p_count >= MAX_OUTSTANDING ? MAX_OUTSTANDING-1 : subint_p_count] += subint_time;
               }
               if (counts[h] > 0 || p_counts[h] > 0 || subint_p_count > 0) {
                  m_timeAtLeastOneAccessOutstanding[h] += subint_time;
               }
            }
         }

         unsigned int subint_p_total = p_total + countPartialPrefetchesForSubinterval(partial_ps, subint_begin, subint_end, MLPMemoryLevels::IGNORE);
         LOG_PRINT("Counted %i total prefetches for this subinterval", subint_p_total);
         if (subint_p_total > 0) {
            m_outstandingPrefetchesAll[subint_p_total >= MAX_OUTSTANDING ? MAX_OUTSTANDING-1 : subint_p_total] += subint_time;
         }

         if (total > 0 || p_total > 0 || subint_p_total > 0) {
            m_timeAtLeastOneAccessOutstandingAll += subint_time;
            LOG_PRINT("Added time %jd to time at least one access outstanding (new value %jd)", 
                      subint_time.getFS(), m_timeAtLeastOneAccessOutstandingAll.getFS());
         }

         prev++;
      }

      delete ts;
   }

   delete partial_ps;
}

// given list of partial prefetches, gives list of endpoints of prefetches, which is used to construct 
// subintervals over which there are no partial prefetches. Must free the returned array.
std::list<SubsecondTime> *RobTimer::getMLPAccountingSubIntervals(std::list<MLPPrefetchStats*> *partial_ps,
                                                                 SubsecondTime interval_start,
                                                                 SubsecondTime interval_end) {
   std::list<SubsecondTime> *result = new std::list<SubsecondTime>();
   result->push_back(interval_start);
   result->push_back(interval_end);

   for (auto &partial_p : *partial_ps) {
      if (partial_p->start_time > interval_start && partial_p->start_time < interval_end)
         result->push_back(partial_p->start_time);
      if (partial_p->end_time > interval_start && partial_p->end_time < interval_end)
         result->push_back(partial_p->end_time);
   }

   result->sort(); // sort
   result->unique(); // remove duplicates

   return result;
}
 
// only counts amount at the level specified, unless if level = IGNORE in which case all prefetches are included
// (so can count total number of prefetches)
int RobTimer::countPartialPrefetchesForSubinterval(std::list<MLPPrefetchStats*> *partial_ps,
                                                   SubsecondTime interval_start, 
                                                   SubsecondTime interval_end,
                                                   MLPMemoryLevels::memlevel_t level) {
   int count = 0;
   for (auto& prefetch : *partial_ps) {
      if (interval_start >= prefetch->start_time && interval_end <= prefetch->end_time
         && ((level > prefetch->start_level && level <= prefetch->end_level) || level == MLPMemoryLevels::IGNORE)) {
         count++;
      }
   }
   return count;
}



/**
* printRob() extended to visualise taint states and my optimisations. 
*/
void RobTimer::printRobSTT()
{
   if (spectre_mitigation != "STT")
   {
      printRob();
      return;
   }

   std::cout << "** ROB state @ "
             << SubsecondTime::divideRounded(now, now.getPeriod())
             << "  size(" << m_num_in_rob << ") total(" << rob.size() << ")"
             << std::endl;

   if (frontend_stalled_until > now)
   {
      std::cout << "   Front-end stalled";
      if (frontend_stalled_until != SubsecondTime::MaxTime())
         std::cout << " until "
                   << SubsecondTime::divideRounded(frontend_stalled_until,
                                                   now.getPeriod());
      if (in_icache_miss)
         std::cout << ", in I-cache miss";
      std::cout << std::endl;
   }

   std::cout << "   RS entries: " << m_rs_entries_used << std::endl;
   std::cout << "   Outstanding loads: " << load_queue.getNumUsed(now)
             << "  stores: " << store_queue.getNumUsed(now) << std::endl;
   std::cout << "   Tainted instructions are coloured yellow." << std::endl;

   for (unsigned int i = 0; i < rob.size(); ++i){
      RobEntry *e = &rob.at(i);
      DynamicMicroOp *uop = e->uop;
      const MicroOp *mop = uop->getMicroOp();

      if(e->cantIssueBecauseOfSpectre)
         std::cout << ANSI_RED;

      else if (e->isTainted)
         std::cout << ANSI_YELLOW;

      std::ostringstream state;
      if (i >= m_num_in_rob)
      {
         state << "PREROB";
      }
      else if (e->done != SubsecondTime::MaxTime())
      {
         uint64_t cycles = e->done > now
            ? SubsecondTime::divideRounded(e->done - now, now.getPeriod())
            : 0;
         state << "DONE@+" << cycles;
      }
      else if (e->ready != SubsecondTime::MaxTime()){
         uint64_t cycles = e->ready > now
            ? SubsecondTime::divideRounded(e->ready - now, now.getPeriod())
            : 0;
         state << "READY@+" << cycles;
      }
      else{
         state << "DEPS";
         for (uint32_t j = 0; j < uop->getDependenciesLength(); ++j)
            state << " " << std::dec << uop->getDependency(j);
      }

      std::ostringstream type;
      if (mop->isLoad())
         type << "LOAD";
      else if (mop->isStore())
         type << "STORE";
      else if (mop->isBranch())
         type << "BRANCH (" << std::setw(2) << uop->getExecLatency() << ")";
      else
         type << "EXEC (" << std::setw(2) << uop->getExecLatency() << ")";

      std::ostringstream registers;
      for (uint32_t j = 0; j < mop->getDestinationRegistersLength(); ++j)
      {
         if (j != 0)
            registers << ", ";
         registers << Sim()->getDecoder()->reg_name(
            mop->getDestinationRegister(j));
      }

      registers << " <- ";

      for (uint32_t j = 0; j < mop->getSourceRegistersLength(); ++j)
      {
         if (j != 0)
            registers << ", ";
         registers << Sim()->getDecoder()->reg_name(
            mop->getSourceRegister(j));
      }

      std::ostringstream stt;
      if (e->isTainted)
         stt << " TNT";
      if (e->isAccess)
         stt << " ACC";
      if(e->cantIssueBecauseOfSpectre)
         stt << " STALL";


      std::ostringstream yrot;
      if(e->isTainted)
         yrot << "yrot=" << e->yrot;

      

      std::cout << "   [" << std::right << std::setw(3) << i << "]  "
                << std::left << std::setw(10) << state.str()
                << std::right << std::setw(10) << uop->getSequenceNumber()
                << "  "
                << std::left << std::setw(18) << type.str()
                << std::setw(32) << registers.str()
                << std::setw(15) << stt.str()
                << std::setw(15) << yrot.str();

      std::cout << Sim()->getDecoder()->inst_name(
                      mop->getInstructionOpcode());

      if (i == vp)
         std::cout << "  <- Visibility Point";

      if (e->isTainted || e->cantIssueBecauseOfSpectre)
         std::cout << ANSI_RESET;

      std::cout << std::endl;
   }
}


void RobTimer::printRob()
{
   std::cout<<"** ROB state @ "<<SubsecondTime::divideRounded(now, now.getPeriod())<<"  size("<<m_num_in_rob<<") total("<<rob.size()<<")"<<std::endl;
   if (frontend_stalled_until > now)
   {
      std::cout<<"   Front-end stalled";
      if (frontend_stalled_until != SubsecondTime::MaxTime())
         std::cout << " until " << SubsecondTime::divideRounded(frontend_stalled_until, now.getPeriod());
      if (in_icache_miss)
         std::cout << ", in I-cache miss";
      std::cout<<std::endl;
   }
   std::cout<<"   RS entries: "<<m_rs_entries_used<<std::endl;
   std::cout<<"   Outstanding loads: "<<load_queue.getNumUsed(now)<<"  stores: "<<store_queue.getNumUsed(now)<<std::endl;
   for(unsigned int i = 0; i < rob.size(); ++i)
   {
      std::cout<<"   ["<<std::setw(3)<<i<<"]  ";
      RobEntry *e = &rob.at(i);

      std::ostringstream state;
      if (i >= m_num_in_rob) state<<"PREROB ";
      else if (e->done != SubsecondTime::MaxTime()) {
         uint64_t cycles;
         if (e->done > now)
            cycles = SubsecondTime::divideRounded(e->done-now, now.getPeriod());
         else
            cycles = 0;
         state<<"DONE@+"<<cycles<<"  ";
      }
      else if (e->ready != SubsecondTime::MaxTime()) {
         uint64_t cycles;
         if (e->ready > now)
            cycles = SubsecondTime::divideRounded(e->ready-now, now.getPeriod());
         else
            cycles = 0;
         state<<"READY@+"<<cycles<<"  ";
      }
      else
      {
         state<<"DEPS ";
         for(uint32_t j = 0; j < e->uop->getDependenciesLength(); j++)
            state << std::dec << e->uop->getDependency(j) << " ";
      }
      std::cout<<std::left<<std::setw(20)<<state.str()<<"   ";
      std::cout<<std::right<<std::setw(10)<<e->uop->getSequenceNumber()<<"  ";
      if (e->uop->getMicroOp()->isLoad())
         std::cout<<"LOAD      ";
      else if (e->uop->getMicroOp()->isStore())
         std::cout<<"STORE     ";
      else if (e->uop->getMicroOp()->isBranch())
         std::cout<<"BRANCH ("<<std::right<<std::setw(2)<<e->uop->getExecLatency()<<") ";
      else
         std::cout<<"EXEC ("<<std::right<<std::setw(2)<<e->uop->getExecLatency()<<") ";
      
      if (e->uop->getMicroOp()->getInstruction())
      {
         std::cout<<std::hex<<e->uop->getMicroOp()->getInstruction()->getAddress()<<std::dec<<": "
                  <<e->uop->getMicroOp()->getInstruction()->getDisassembly();
         if (e->uop->getMicroOp()->isLoad() || e->uop->getMicroOp()->isStore())
            std::cout<<"  {0x"<<std::hex<<e->uop->getAddress().address<<std::dec<<"}";
      }
      else
         std::cout<<"(dynamic)";

      if(i == vp){
         std::cout << "                <- Visibility Point";
      }
      
      std::cout<<std::endl;
   }
}
