/**
* Hint predictor implementation. 
* - Harold
*/

#ifndef HINT_PREDICTOR_HPP_
#define HINT_PREDICTOR_HPP_

#include <fixed_types.h>

class HintPredictor {
    
    public:
        HintPredictor(int size);
        // return true if taint, false if no taint.
        bool predict(IntPtr pc);
        void update(IntPtr pc, bool hint_buffer_hit);
        void printPredictorTable();
    private:
        
        enum PredictorState{
            STRONGLY_TAINT,
            WEAKLY_TAINT,
            WEAKLY_NO_TAINT,
            STRONGLY_NO_TAINT
        };
    
        int predictor_size;
        int rr_ptr;
        IntPtr *ptr_array;
        PredictorState *state_array;
        bool *valid_arr;
        PredictorState nextState(PredictorState currentState, bool taint);
        
};

#endif