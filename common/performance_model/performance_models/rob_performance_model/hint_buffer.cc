#include <hint_buffer.h>
#include <iostream>

HintBuffer::HintBuffer(int size) 
    : buffer_size(size)
    , rr_ptr(0)
    , start_arr(new IntPtr[size])
    , size_arr(new uint32_t[size])
    , valid_arr(new bool[size])
{
    for(int i = 0; i < buffer_size; i++)
        valid_arr[i] = false;
}

void HintBuffer::hint(IntPtr start, uint32_t s){
    
    // find first invalid entry
    for(int i = 0; i < buffer_size; i++){
        if(valid_arr[i]) continue;
        start_arr[i] = start;
        size_arr[i] = s;
        valid_arr[i] = true;
        return;
    }
    
    // if none is found, then evict and increment rr_ptr
    start_arr[rr_ptr] = start;
    size_arr[rr_ptr] = s;
    valid_arr[rr_ptr] = true;
    rr_ptr = (rr_ptr + 1) % buffer_size;
}

bool HintBuffer::check(IntPtr addr){
    for(int i = 0; i < buffer_size; i++){
        if(!valid_arr[i]) continue;
        IntPtr start = start_arr[i];
        uint32_t s = size_arr[i];
        IntPtr end = start + s;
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
        int s = size_arr[i];
        IntPtr end = start + s;
        if(addr >= start && addr < end){
            valid_arr[i] = false;
        }
    }
}