#include <1bit_bimodal_hint_predictor.h>

/*
1 bit hint predictor, each predictor table entry keeps a single bit. 1 means safe, 0 means unsafe.
*/

BimodalHintPredictor1Bit::BimodalHintPredictor1Bit(int log_size, int modality) 
    : log_size(log_size)
    , size(1 << log_size)
    , modality(modality)
{
    predictor_table = new bool[size];
    for(int i = 0; i < size; i++)
        predictor_table[i] = false;
}

/*
Makes a prediction, given instruction PC. Returns true if taint. However, in actual hardware, a
1 in the table represents safe (S), which means no taint, so that the history table can be intuitively
0-initialised. This design choice was selected after the
Sniper implementation, which does not influence performance. 
I did not change it to reflect that due to time constraints.
*/
bool BimodalHintPredictor1Bit::predict(IntPtr pc){
    IntPtr mask = (1 << log_size) - 1; //take least significant 10 bits
    IntPtr masked_pc = mask & pc;      // mask it
    return !predictor_table[masked_pc]; // and check the predictor table. 
}

/*
Updates the predictor table.
*/
void BimodalHintPredictor1Bit::update(IntPtr pc, bool hint_buffer_hit){
    IntPtr mask = (1 << log_size) - 1;
    IntPtr masked_pc = mask & pc;
    predictor_table[masked_pc] = hint_buffer_hit;
}

void BimodalHintPredictor1Bit::printPredictorTable(){
}

int BimodalHintPredictor1Bit::getSize(){
    return size;
}