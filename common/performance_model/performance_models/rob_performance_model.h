#ifndef ROB_PERFORMANCE_MODEL_H
#define ROB_PERFORMANCE_MODEL_H

#include "micro_op_performance_model.h"
#include "rob_timer.h"
#include <vector>

class RobPerformanceModel : public MicroOpPerformanceModel
{
public:
   RobPerformanceModel(Core *core);
   ~RobPerformanceModel();

   std::vector<UInt64>& getFSIDSequence();
   std::unordered_map<IntPtr, UInt64>& getSpectreBoundStalls();
   uint64_t getFsabHits();
   uint64_t getFsabMisses();
protected:
   virtual boost::tuple<uint64_t,uint64_t> simulate(const std::vector<DynamicMicroOp*>& insts);
   virtual void notifyElapsedTimeUpdate();
private:
   RobTimer rob_timer;
};

#endif
