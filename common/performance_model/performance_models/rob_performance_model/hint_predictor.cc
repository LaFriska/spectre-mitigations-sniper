#include <hint_predictor.h>
#include <log.h>

#define ST PredictorState::STRONGLY_TAINT
#define WT PredictorState::WEAKLY_TAINT
#define WNT PredictorState::WEAKLY_NO_TAINT
#define SNT PredictorState::STRONGLY_NO_TAINT

// Initial state of the predictor. We set to weakly no-taint, to improve efficiency.
// This comes from the simple observation that a static instruction hitting the buffer
// has a higher chance that it will hit the buffer again
#define INITIAL_STATE WNT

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
            return state == ST || state == WT;
        }
    }
    return true; // taint by default.
}

HintPredictor::PredictorState HintPredictor::nextState(PredictorState currentState, bool taint){
    switch (currentState) {
        case ST:
            return taint ? ST : WT;

        case WT:
            return taint ? ST : WNT;

        case WNT:
            return taint ? WT : SNT;

        case SNT:
            return taint ? WNT : SNT;
    }
    
    LOG_ASSERT_ERROR(false, "hint predictor state falls outside of valid range");
}

void HintPredictor::update(IntPtr pc, bool hint_buffer_hit){
    
    // printPredictorTable();
    
    if(hint_buffer_hit){
        
        // first check for valid entries
        for(int i = 0; i < predictor_size; i++){
            if(valid_arr[i] && ptr_array[i] == pc){
                state_array[i] = nextState(state_array[i], false);
                return;
            }
        }
        
        //now check invalid ones 
        for(int i = 0; i < predictor_size; i++){
            if(!valid_arr[i]){
                valid_arr[i] = true;
                ptr_array[i] = pc;
                state_array[i] = INITIAL_STATE;
                return;
            }
        }
        
        // no available entries, evict. 
        ptr_array[rr_ptr] = pc;
        valid_arr[rr_ptr] = true;
        state_array[rr_ptr] = INITIAL_STATE;
        rr_ptr = (rr_ptr + 1) % predictor_size;
        
    }else{
        
        // first check for valid entries
        for(int i = 0; i < predictor_size; i++){
            if(valid_arr[i] && ptr_array[i] == pc){
                state_array[i] = nextState(state_array[i], true);
                return;
            }
        }
        
        // if no valid entries correspond to pc, do nothing,
        // because by default STTHint will taint if no valid entries
        // in predictor table. 
    }
    
}

void HintPredictor::printPredictorTable() {
    static const char* state_names[] = {
        "STRONGLY_TAINT", "WEAKLY_TAINT", "WEAKLY_NO_TAINT", "STRONGLY_NO_TAINT"
    };

    fprintf(stderr, "=== HintPredictor Table (size=%d, rr_ptr=%d) ===\n", predictor_size, rr_ptr);
    fprintf(stderr, "%-6s %-18s %-20s %s\n", "Idx", "PC", "State", "Valid");
    fprintf(stderr, "------------------------------------------------------\n");

    for (int i = 0; i < predictor_size; i++) {
        if (valid_arr[i]) {
            fprintf(stderr, "%-6d 0x%-16lx %-20s %s\n",
                    i,
                    (unsigned long)ptr_array[i],
                    state_names[static_cast<int>(state_array[i])],
                    "yes");
        } else {
            fprintf(stderr, "%-6d %-18s %-20s %s\n",
                    i, "-", "-", "no");
        }
    }
    fprintf(stderr, "========================================================\n");
}