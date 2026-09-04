#include <hint_predictor.h>

HintPredictor::HintPredictor(int size)
: predictor_size(size)
, rr_ptr(0)
, ptr_array(new IntPtr[size])
, state_array(new PredictorState[size])
, valid_arr(new bool[size])
{
    for(int i = 0; i < predictor_size; i++)
        valid_arr[i] = false;
}

bool HintPredictor::predict(IntPtr pc){
    for(int i = 0; i < predictor_size; i++){
        if(!valid_arr[i]) continue;
        if(pc == ptr_array[i]){
            PredictorState state = state_array[i];
            return state == PredictorState::STRONGLY_TAINT || PredictorState::WEAKLY_TAINT;
        }
    }
    return true; // taint by default.
}