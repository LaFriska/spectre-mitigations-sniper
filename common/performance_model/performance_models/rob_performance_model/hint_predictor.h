/**
* Hint predictor implementation. 
* - Harold
*/

#ifndef HINT_PREDICTOR_HPP_
#define HINT_PREDICTOR_HPP_

#include <fixed_types.h>

class HintPredictor {
    
    public:
        // return true if taint, false if no taint.
        virtual ~HintPredictor() = default; 
        virtual bool predict(IntPtr pc) = 0;
        virtual void update(IntPtr pc, bool hint_buffer_hit) = 0;
        virtual void printPredictorTable() = 0;
        virtual int getSize() = 0;
        
};

#endif