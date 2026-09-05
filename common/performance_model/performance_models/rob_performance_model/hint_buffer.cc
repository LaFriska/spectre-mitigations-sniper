#include <hint_buffer.h>
#include <iostream>

HintBuffer::HintBuffer(int size) 
    : buffer_size(size)
    , rr_ptr(0)
    , start_arr(new IntPtr[size])
    , end_arr(new IntPtr[size])
    , valid_arr(new bool[size])
{
    for(int i = 0; i < buffer_size; i++)
        valid_arr[i] = false;
}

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
        return;
    }
    
    // if none is found, then evict and increment rr_ptr
    start_arr[rr_ptr] = start;
    end_arr[rr_ptr] = end;
    valid_arr[rr_ptr] = true;
    rr_ptr = (rr_ptr + 1) % buffer_size;
}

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
void HintBuffer::unhint(IntPtr addr){
    for(int i = 0; i < buffer_size; i++){
        if(!valid_arr[i]) continue;
        IntPtr start = start_arr[i];
        IntPtr end = end_arr[i];
        if(addr >= start && addr < end){
            valid_arr[i] = false;
        }
    }
}

void HintBuffer::printHintBuffer() {
    fprintf(stderr, "=== HintBuffer Table (size=%d, rr_ptr=%d) ===\n", buffer_size, rr_ptr);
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