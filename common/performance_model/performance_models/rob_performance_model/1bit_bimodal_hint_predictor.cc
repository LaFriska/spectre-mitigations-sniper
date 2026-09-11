#include <1bit_bimodal_hint_predictor.h>

BimodalHintPredictor1Bit::BimodalHintPredictor1Bit(int log_size, int modality) 
    : log_size(log_size)
    , size(1 << log_size)
    , modality(modality)
{
    predictor_table = new bool[size];
    for(int i = 0; i < size; i++)
        predictor_table[i] = false;
}

bool BimodalHintPredictor1Bit::predict(IntPtr pc){
    IntPtr mask = (1 << log_size) - 1;
    IntPtr masked_pc = mask & pc;
    return !predictor_table[masked_pc];
}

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