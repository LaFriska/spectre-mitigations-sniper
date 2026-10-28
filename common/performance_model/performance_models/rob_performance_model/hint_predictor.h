#ifndef HINT_PREDICTOR_HPP_
#define HINT_PREDICTOR_HPP_

#include <fixed_types.h>

/*
This is the hint predictor used to facilitate STTHint. Please refer to chapter 5 of the report.
This is basically an abstract class since originally I wanted to experiment with different predictor
models, but I find that the simplest predictor (1 bit bimodal hint predictor) already gives me a very
high prediction accuracy, so there's not really a need to introduce additional hardware overhead just
to improve it.
*/
class HintPredictor {
    
    public:
        // See 1bit_bimodal_hint_predictor.cc for implementation details
        virtual ~HintPredictor() = default; 
        virtual bool predict(IntPtr pc) = 0;
        virtual void update(IntPtr pc, bool hint_buffer_hit) = 0;
        virtual void printPredictorTable() = 0;
        virtual int getSize() = 0;
        
};

#endif