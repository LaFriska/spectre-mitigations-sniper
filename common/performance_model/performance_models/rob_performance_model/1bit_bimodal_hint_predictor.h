/**
* Bimodal hint predictor
* - Harold
*/

#ifndef BIMODAL_HINT_PREDICTOR_HPP_
#define BIMODAL_HINT_PREDICTOR_HPP_

#include <hint_predictor.h>

/*
* See hint_predictor.h and 1bit_bimodal_hint_predictor.cc for documentation.
*/
class BimodalHintPredictor1Bit : public HintPredictor {
    public:
        BimodalHintPredictor1Bit(int log_size, int modality);
        bool predict(IntPtr pc);
        void update(IntPtr pc, bool hint_buffer_hit);
        void printPredictorTable();
        int getSize();
    private:
        bool *predictor_table;
        const int log_size;
        const int size;
        const int modality;
};

#endif