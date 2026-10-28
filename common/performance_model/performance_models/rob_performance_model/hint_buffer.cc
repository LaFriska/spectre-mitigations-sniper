#include <hint_buffer.h>
#include <iostream>

/*
This is the hint buffer, a lightweight hardware buffer that stores hints (refer to report chapter 5). 
*/
HintBuffer::HintBuffer(int size) 
    : buffer_size(size)
    , n(0)
    , start_arr(new IntPtr[size])
    , end_arr(new IntPtr[size])
    , valid_arr(new bool[size])
{
    // initialisation: invalid all entries.
    for(int i = 0; i < buffer_size; i++)
        valid_arr[i] = false;
}

// Returns number of elements in the buffer
int HintBuffer::num_elems(){
    return n;
}

// executes an shint instruction.
void HintBuffer::hint(IntPtr start, IntPtr end){
    
    //optimisation: extend existing buffer if possible (hinting adjacent memory objects, such as stack variables)
    for(int i = 0; i < buffer_size; i++){
        if(!valid_arr[i]) continue;
        if(start_arr[i] == end){
            start_arr[i] = start;
            return;
        }else if(end_arr[i] == start){
            end_arr[i] = end;
            return;
        }
    }
    
    // find first invalid entry
    for(int i = 0; i < buffer_size; i++){
        if(valid_arr[i]) continue;
        start_arr[i] = start;
        end_arr[i] = end;
        valid_arr[i] = true;
        n++;
        return;
    }
    
    // if none is found, don't hint
}

/*
Checks if an address hits or misses the hint buffer
*/
bool HintBuffer::check(IntPtr addr){
    for(int i = 0; i < buffer_size; i++){
        if(!valid_arr[i]) continue;
        IntPtr start = start_arr[i];
        IntPtr end = end_arr[i];
        if(addr >= start && addr < end) {
            return true; // hit!
        }
    }
    return false; // miss
}

/*
Executes a sunhint instruction, invalidate all hints containing addr.
*/
void HintBuffer::unhint(IntPtr addr){
    for(int i = 0; i < buffer_size; i++){
        if(!valid_arr[i]) continue;
        IntPtr start = start_arr[i];
        IntPtr end = end_arr[i];
        if(addr >= start && addr < end){
            n--;
            valid_arr[i] = false;
        }
    }
}

/*
This is used for debugging purposes, it prints the hint buffer. 
Acknowledgement: this function is AI-generated, used only for debugging,
                 it does not influence the correctness of the buffer.
*/
void HintBuffer::printHintBuffer() {
    fprintf(stderr, "=== HintBuffer Table (size=%d, num_elems=%d) ===\n", buffer_size, n);
    fprintf(stderr, "%-6s %-18s %-18s %-12s %s\n", "Idx", "Start", "End", "Size", "Valid");
    fprintf(stderr, "------------------------------------------------------\n");

    for (int i = 0; i < buffer_size; i++) {
        if (valid_arr[i]) {
            fprintf(stderr, "%-6d 0x%-16lx 0x%-16lx %-12lu %s\n",
                    i,
                    (unsigned long)start_arr[i],
                    (unsigned long)end_arr[i],
                    (unsigned long)(end_arr[i] - start_arr[i]),
                    "yes");
        } else {
            fprintf(stderr, "%-6d %-18s %-18s %-12s %s\n",
                    i, "-", "-", "-", "no");
        }
    }
    fprintf(stderr, "========================================================\n");
}