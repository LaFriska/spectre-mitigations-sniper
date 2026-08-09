/*This file is covered under the Interval Academic License, see LICENCE.academic
*
* Courtesy to Adnan Hasnat, Wim Heirman and Shoaib Akram. (2024). This file incorporates
* their original open-sourced MLP stack implementation found here: https://github.com/Tridecatrix/mlp-stacks-sniper.
*/

#ifndef ROBTIMER_HPP_
#define ROBTIMER_HPP_

#define ANSI_RED "\033[31m"
#define ANSI_YELLOW "\033[33m"
#define ANSI_RESET "\033[0m"

#define NO_UPDATE_FSAB 0
#define UPDATE_FSAB 1
#define UPDATED_FSAB 2

//FSAB insertion policies
#define IP_SATP 0
#define IP_ALL  1

#include "interval_timer.h"
#include "rob_contention.h"
#include "stats.h"
#include "mlp-prefetch-accounting.h"
#include <unordered_map>
#include <unordered_set>
#include "fsab.hpp"
#include <deque>
#include <list>

class RobTimer
{
private:
   class RobEntry
   {
      private:
         static const size_t MAX_INLINE_DEPENDANTS = 8;
         size_t numInlineDependants;
         RobEntry* inlineDependants[MAX_INLINE_DEPENDANTS];
         std::vector<RobEntry*> *vectorDependants;
         std::vector<uint64_t> addressProducers;

      public:
         void init(DynamicMicroOp *uop, UInt64 sequenceNumber);
         void free();

         void addDependant(RobEntry* dep);
         uint64_t getNumDependants() const;
         RobEntry* getDependant(size_t idx) const;

         void addAddressProducer(UInt64 sequenceNumber) { addressProducers.push_back(sequenceNumber); }
         UInt64 getNumAddressProducers() const { return addressProducers.size(); }
         UInt64 getAddressProducer(size_t idx) const { return addressProducers.at(idx); }

         DynamicMicroOp *uop;
         SubsecondTime dispatched;
         SubsecondTime ready;    // Once all dependencies are resolved, cycle number that this uop becomes ready for issue
         SubsecondTime readyMax; // While some but not all dependencies are resolved, keep the time of the latest known resolving dependency
         SubsecondTime addressReady;
         SubsecondTime addressReadyMax;
         SubsecondTime issued;
         SubsecondTime done;

         // Speculative taint tracking
         // set/get these fields directly. 
         bool isAccess;
         // FSAB optimisation allowing tainted transmitters given that this is an access instruction.
         bool allowTaintedTransmitters; 
         // Whether this instruction had already updated FSAB
         bool hasUpdatedFSAB;
         bool fsabHitMissAlreadyAccounted;

         bool isTainted;
         UInt64 yrot;
         //whether there's multiple accessors, FSAB optimisations do not apply to 
         // transmitters with multiple accessors for security reasons.
         bool multipleAccessors;

         //Finding FSL. fsid only makes sense if isAccess = true
         // we define fsid=0 as undefined or nonexistent value
         UInt64 fsid;
         // set if and only if the instruction cannot issue *solely* because of spectre mitigations,
         bool cantIssueBecauseOfSpectre;

         //Time when this instruction started spectre bound. Undefined when cantIssueBecauseOfSpectre is false
         UInt64 spectreBoundStart;
         //total num of cycles spectre bounded.
         UInt64 numCyclesSpectreBound;
   };

   // configs
   const String spectre_mitigation;
   const bool useFSAB;
   const uint64_t fsabSize;
   const bool doPrintRob;

   // For finding false secret Locality and other important data to optimise stt
   std::unordered_map<UInt64, UInt64> addressToFSID;
   UInt64 nextFSID;

   //used to cache false secret addresses.
   FSABuffer fsab;

   const uint64_t dispatchWidth;
   const uint64_t commitWidth;
   const uint64_t windowSize;
   const uint64_t rsEntries;
   const uint64_t misprediction_penalty;
   const bool m_store_to_load_forwarding;
   const bool m_no_address_disambiguation;
   const bool inorder;

   // std::unordered_map<std::string, int> ages;
   std::unordered_set<UInt64> recordedAccessSeqs;

   Core *m_core;

   typedef CircularQueue<RobEntry> Rob;
   Rob rob;
   uint64_t m_num_in_rob;
   uint64_t m_rs_entries_used;
   RobContention *m_rob_contention;

   ComponentTime now;
   SubsecondTime frontend_stalled_until;
   bool in_icache_miss;
   SubsecondTime last_store_done;
   ContentionModel load_queue;
   ContentionModel store_queue;

   uint64_t nextSequenceNumber;
   bool will_skip;
   SubsecondTime time_skipped;

   RegisterDependencies* const registerDependencies;
   MemoryDependencies* const memoryDependencies;

   int addressMask;

   UInt64 m_uop_type_count[MicroOp::UOP_SUBTYPE_SIZE];
   UInt64 m_uops_total;
   UInt64 m_uops_x87;
   UInt64 m_uops_pause;

   uint64_t m_numICacheOverlapped;
   uint64_t m_numBPredOverlapped;
   uint64_t m_numDCacheOverlapped;

   uint64_t m_numLongLatencyLoads;
   uint64_t m_numTotalLongLatencyLoadLatency;

   uint64_t m_numSerializationInsns;
   uint64_t m_totalSerializationLatency;

   uint64_t m_totalHiddenDCacheLatency;
   uint64_t m_totalHiddenLongerDCacheLatency;
   uint64_t m_numHiddenLongerDCacheLatency;

   SubsecondTime m_outstandingLongLatencyInsns;
   SubsecondTime m_outstandingLongLatencyCycles;
   SubsecondTime m_lastAccountedMemoryCycle;

   uint64_t m_loads_count;
   SubsecondTime m_loads_latency;
   uint64_t m_stores_count;
   SubsecondTime m_stores_latency;

   uint64_t m_totalProducerInsDistance;
   uint64_t m_totalConsumers;
   std::vector<uint64_t> m_producerInsDistance;

   PerformanceModel *perf;
   

#if DEBUG_IT_INSN_PRINT
   FILE *m_insn_log;
#endif

   uint64_t m_numMfenceInsns;
   uint64_t m_totalMfenceLatency;

   // CPI stacks
   SubsecondTime m_cpiBase;
   SubsecondTime m_cpiBranchPredictor;
   SubsecondTime m_cpiSerialization;
   SubsecondTime m_cpiRSFull;

   std::vector<SubsecondTime> m_cpiInstructionCache;
   std::vector<SubsecondTime> m_cpiDataCache;

   SubsecondTime *m_cpiCurrentFrontEndStall;

   const bool m_mlp_histogram;
   static const unsigned int MAX_OUTSTANDING = 64;
   // number of simulation intervals between each MLP count
   const int m_mlp_count_interval; 
   int m_intervalsSinceLastCount;
   SubsecondTime m_timeSinceLastCount;
   // one entry per memlevel per number of outstanding
   std::vector<std::vector<SubsecondTime>> m_outstandingLoads;
   std::vector<std::vector<SubsecondTime>> m_outstandingPrefetches;
   // one entry per memlevel; includes prefetches and loads
   std::vector<SubsecondTime> m_timeAtLeastOneAccessOutstanding; 
   // one entry per number of outstanding
   std::vector<SubsecondTime> m_outstandingLoadsAll;
   std::vector<SubsecondTime> m_outstandingPrefetchesAll; 
   SubsecondTime m_timeAtLeastOneAccessOutstandingAll;

   // Used for speculative taint tracking: index into the Rob in which older instructions are known to be nonspeculative. 
   // Note that many comparisons should be between the sequence numbers of instruction pointed by the VP, not by this index
   // itself.
   UInt32 vp;
   uint64_t multiAccessorStallCount;
   std::unordered_set<uint64_t> stalledTransmittersWithMultiAccessors;

   RobEntry *findEntryBySequenceNumber(UInt64 sequenceNumber);
   SubsecondTime* findCpiComponent();
   void countOutstandingMemop(SubsecondTime time);
   std::list<SubsecondTime> *getMLPAccountingSubIntervals(std::list<MLPPrefetchStats*> *partial_ps,
                                                                    SubsecondTime interval_start,
                                                                    SubsecondTime interval_end);
   int countPartialPrefetchesForSubinterval(std::list<MLPPrefetchStats*> *partial_ps,
                                                      SubsecondTime interval_start, 
                                                      SubsecondTime interval_end,
                                                      MLPMemoryLevels::memlevel_t level);

   void printRobSTT();
   void printRob();

   void execute(uint64_t& instructionsExecuted, SubsecondTime& latency);
   SubsecondTime doDispatch(SubsecondTime **cpiComponent);
   bool isVisible(uint64_t instIndex);
   SubsecondTime doIssue();
   SubsecondTime doCommit(uint64_t& instructionsExecuted);
   RobEntry *getYoungestOlderMatchingSpeculativeStore(uint64_t idx, UInt64 addr);
   void issueInstruction(uint64_t idx, SubsecondTime &next_event);

   // Visibility point tracking
   void updateVisibilityPoint();
   bool spectreVpModelInstructionPredicate(RobEntry *ent);
   bool futuristicVpModelInstructionPredicate(RobEntry *ent);

   //tainting / untainting
   void taint(RobEntry *ent);
   void untaint();
   bool isAccess(DynamicMicroOp *uop);

public:

   //FSAB hit/miss rates
   uint64_t fsabHits;
   uint64_t fsabMisses;

//public to record data in performance model
   std::vector<UInt64> fsidSequence;

   //maps static instruction virtual address to number of cycle of spectre-bound stalls
   // it is responsible.
   std::unordered_map<IntPtr, UInt64> spectreBoundStalls;

   RobTimer(Core *core, PerformanceModel *perf, const CoreModel *core_model, int misprediction_penalty, int dispatch_width, int window_size);
   ~RobTimer();

   boost::tuple<uint64_t,SubsecondTime> simulate(const std::vector<DynamicMicroOp*>& insts);
   void synchronize(SubsecondTime time);
};

#endif /* ROBTIMER_H_ */
