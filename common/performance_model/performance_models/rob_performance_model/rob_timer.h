/*This file is covered under the Interval Academic License, see LICENCE.academic
*
* Courtesy to Adnan Hasnat, Wim Heirman and Shoaib Akram. (2024). This file incorporates
* their original open-sourced MLP stack implementation found here: https://github.com/Tridecatrix/mlp-stacks-sniper.
*/

#ifndef ROBTIMER_HPP_
#define ROBTIMER_HPP_

#include "subsecond_time.h"
#define ANSI_RED "\033[31m"
#define ANSI_YELLOW "\033[33m"
#define ANSI_RESET "\033[0m"

#include "interval_timer.h"
#include "rob_contention.h"
#include "stats.h"
#include "mlp-prefetch-accounting.h"
#include <unordered_map>
#include <unordered_set>
#include <deque>
#include <list>

class RobTimer
{
private:
   struct STTBlameSegment {
      IntPtr transmitterPC;
      IntPtr accessorPC;
      UInt64 cycles;
   };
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
         bool isTainted;
         UInt64 yrot;
         // set if and only if the instruction cannot issue *solely* because of spectre mitigations,

         // TODO get rid of this and use more accurate cycle accounting algorithm
         bool cantIssueBecauseOfSpectre;
         UInt64 spectreBoundStart;
         UInt64 numCyclesSpectreBound;

         // variables for our instruction blame, and accurate lost cycles 
         // due to spectre calculation
         UInt64 nstt_readyMax; // approximation of ready if without STT.
         UInt64 nstt_resultReady;
         UInt64 nstt_done;
         UInt64 nstt_rob_head_entry;
         UInt64 cycle_entered_rob_head;

         //attributes segments of cycles lost in total inflight lifetime of this instruction to transmitter and
         //accessor addresses in order. This will give us a more accurate instruction blame.
         std::vector<STTBlameSegment> blameSegments;
         IntPtr accessorPC;

   };

   // type of spectre mitigation: STT, DelayExecute, or just Baseline (insecure processor)
   const String spectre_mitigation;
   // types of STT side channels being closed
   const bool blockExplicitLoads;
   const bool blockExplicitTimingArithmetic;
   const bool blockImplicitBranches;
   const bool blockImplicitStoreLoadForwarding;
   const bool blockImplicitMemorySpeculation;

   const bool doPrintRob;
   const uint64_t dispatchWidth;
   const uint64_t commitWidth;
   const uint64_t windowSize;
   const uint64_t rsEntries;
   const uint64_t misprediction_penalty;
   const bool m_store_to_load_forwarding;
   const bool m_no_address_disambiguation;
   const bool inorder;

   // std::unordered_map<std::string, int> ages;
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

   // for keeping track of hypothetical related to no stt
   UInt64 nstt_last_commit_cycle; // the last cycle an instruction could've committed if no STT
   UInt32 nstt_commits_this_cycle; // number of instructions commited on nstt_last_commit_cycle
   bool nstt_commit_initialized; // initialisation purposes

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

   UInt64 s_total_cycles_blamed;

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
   bool isTransmitter(uint64_t instIndex);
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

   //helpers
   void markHead();
   void accountHead();
   void hideBlameSegments(std::vector<STTBlameSegment>& segments, UInt64 keep);
   void accountSTTParallelism(SubsecondTime time);

public:
   // Blame stacks: which static instruction addresses make up x%
   // number of transmitters or accessors? 
   // Maps static addresses to number of blamed stalls
   std::unordered_map<IntPtr, UInt64> s_accessor_blame;
   std::unordered_map<IntPtr, UInt64> s_transmitter_blame;

   // maps static instruction addresses to the total cycles stalled while accounting parallelism
   // (i.e. no hiding behind rob head)
   std::unordered_map<IntPtr, UInt64> s_accessor_parallelism;
   std::unordered_map<IntPtr, UInt64> s_transmitter_parallelism;
   UInt64 s_cycles_parallelism_denom; // total numebr of cycles where there's at least one transmitter in the ROB that stalls

   RobTimer(Core *core, PerformanceModel *perf, const CoreModel *core_model, int misprediction_penalty, int dispatch_width, int window_size);
   ~RobTimer();

   boost::tuple<uint64_t,SubsecondTime> simulate(const std::vector<DynamicMicroOp*>& insts);
   void synchronize(SubsecondTime time);
};

#endif /* ROBTIMER_H_ */
