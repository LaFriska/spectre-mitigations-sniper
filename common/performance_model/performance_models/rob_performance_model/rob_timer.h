/*This file is covered under the Interval Academic License, see LICENCE.academic */

#ifndef ROBTIMER_HPP_
#define ROBTIMER_HPP_

#include "subsecond_time.h"

// ANSI colour codes for pretty printing:
#define ANSI_RED "\033[31m"
#define ANSI_YELLOW "\033[33m"
#define ANSI_RESET "\033[0m"

#include "interval_timer.h"
#include "rob_contention.h"
#include "stats.h"
#include <unordered_map>
#include <unordered_set>
#include <deque>
#include <list>
#include <hint_buffer.h>
#include <hint_predictor.h>
#include <instruction.h>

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

         // STT-related fields:
         
         // Is this instruction an accessor?
         bool isAccess;
         // Is this instruction tainted?
         bool isTainted;
         // If tainted, what's the youngest root of taint?
         UInt64 yrot;
         
         // Sniper removes dependencies when they resolve. Sniper's removal of dependencies
         // semantically removing them means the producer is *done*, not *non-speculative*.
         // Thus, we need to keep track of resolved dependencies for an accurate taint tracking. 
         std::vector<UInt64> resolvedProducers;
         
         // this is the same as DelayWakeup bit in the report. If this bit is set, only wakeup
         // dependent instructions when this instruction has passed the visibility point.
         bool delayDataForward;
         // set if currently the instruction can't issue solely because of spectre
         bool cantIssueBecauseOfSpectre;
         
         // Used to track instruction blame.
         
         // set if and only if this instruction stalled at some point due to spectre mitigations.
         bool isSpectreStalled;
         // PC of youngest root of taint.
         IntPtr accessorPC;
         
         // Tracking ALL taint roots, not just the youngest one
         // This tracks a vector of pairs, each pair's fst is the sequence number, and the pair's snd
         // is the instruction PC.
         std::set<std::pair<UInt64, IntPtr>> taintRoots;

   };

   // What spectre mitigation? Could be Baseline, STT, STTHint, or DelayExecution.
   const String spectre_mitigation;
   // Which side-channels does this STT implementation close?
   const bool blockExplicitLoads;
   const bool blockExplicitTimingArithmetic;
   const bool blockImplicitBranches;
   const bool blockImplicitStoreLoadForwarding;
   const bool blockImplicitMemorySpeculation;
   // Whether or not to enable stthint.
   const bool stthint;
   
   // See hint_buffer.h and hint_buffer.cc
   HintBuffer *hintBuffer;
   // See hint_predictor.h and 1bit_bimodal_hint_predictor.cc.
   HintPredictor *hintPredictor;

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
   std::vector<std::vector<SubsecondTime>> m_outstandingLoads;
   std::vector<SubsecondTime> m_outstandingLoadsAll;

   // Used for speculative taint tracking: index into the ROB in which older instructions are known to be nonspeculative. 
   // Note that many comparisons should be between the sequence numbers of instruction pointed by the VP, not by this index
   // itself.
   UInt32 vp;

   // Hint predictor hits
   UInt64 numCorrectHintPrediction;
   // hint predictor misses
   UInt64 numHintMisprediction;
   // total number shint instructions executed
   UInt64 numSHints;
   // total number of sunhint instructions executed.
   UInt64 numSUNHints;

   RobEntry *findEntryBySequenceNumber(UInt64 sequenceNumber);
   SubsecondTime* findCpiComponent();
   void countOutstandingMemop(SubsecondTime time);

   void printRobSTT();
   void printRob();

   void execute(uint64_t& instructionsExecuted, SubsecondTime& latency);
   SubsecondTime doDispatch(SubsecondTime **cpiComponent);
   // Is the instruction pass the visibility point?
   bool isVisible(uint64_t instIndex);
   // Is this instruction classified as a possible transmitter
   bool isTransmitter(uint64_t instIndex);
   // Is this instruction shint or sunhint?
   const HintInstruction *isSTTHintInstruction(DynamicMicroOp *uop);
   SubsecondTime doIssue();
   SubsecondTime doCommit(uint64_t& instructionsExecuted);
   // This function is no longer used, but I have left it here in case it is needed.
   RobEntry *getYoungestOlderMatchingSpeculativeStore(uint64_t idx, UInt64 addr);
   // Refactored code from issueInstruction, which forwards data to dependents. This is 
   // called as usual in issueInstruction for loads classified as safe, and hits the hint buffer, 
   // or loads classified as unsafe. However, this process is delayed for loads classified as safe but 
   // misses hint buffeer.
   void forwardDataToDependents(RobEntry *entry, SubsecondTime producerReady);
   void issueInstruction(uint64_t idx, SubsecondTime &next_event);

   // Visibility point tracking
   void updateVisibilityPoint();
   
   // These predicates determines whether an instruction given a ROB entry has
   // passed the VP. The spectre threat model is used, which means only 
   // spectreVpModelInstructionPredicate is defined. futuristicVpModelInstructionPredicate
   // should be implemented in case we want to generalise STTHint over to TEAs exploiting other instructions
   // that can cause a squash of younger instructions.
   bool spectreVpModelInstructionPredicate(RobEntry *ent);
   bool futuristicVpModelInstructionPredicate(RobEntry *ent);

   // taints a newly dispatched ROB entry.
   void taint(RobEntry *ent);
   // helper for taint
   void considerTaint(RobEntry *ent, uint64_t prodseq);
   // untaints as instructions pass the visibility point.
   void untaint();
   // Is this instruction an accessor? For spectre threat model, isAccess if and only if instruction
   // is a load.
   bool isAccess(DynamicMicroOp *uop);
   //delayed forward data to dependant instructions
   void delayForward();

public:

   // The following metrics are public, so that the RobPerformanceModel class 
   // can access them and pass them to Simulator class.

   // These hash tables are our instruction blames:
   // mapping instruction PC to accessor/transmitter blame portions.
   std::unordered_map<IntPtr, UInt64> s_accessor_blame;
   std::unordered_map<IntPtr, UInt64> s_transmitter_blame;
   // Baseline blame: simple, every instruction is accounted. 
   // I want to find which instructions are the most "popular", which
   // should be a good way to compare against accessor/transmitter blames.
   // I experimented with this, but it's not *that* insightful, so I decided to
   // leave it out of the report. 
   std::unordered_map<IntPtr, UInt64> s_baseline_blame;
   
   // bold T from the report (total number of transmitters that stalled at least 1 cycle), which
   // is the denominator used for the transmitter blame.
   UInt64 s_num_transmitters_stalled;
   // bold A from the report (total number of accessors responsible for at least one transmitter that stalled at least 1 cycle),
   // which is the denominator for the accessor blame.
   UInt64 s_num_accessors_responsible;

   RobTimer(Core *core, PerformanceModel *perf, const CoreModel *core_model, int misprediction_penalty, int dispatch_width, int window_size);
   ~RobTimer();

   boost::tuple<uint64_t,SubsecondTime> simulate(const std::vector<DynamicMicroOp*>& insts);
   void synchronize(SubsecondTime time);
};

#endif /* ROBTIMER_H_ */
