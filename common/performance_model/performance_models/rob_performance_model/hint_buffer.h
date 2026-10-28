/**
* Hint buffer implementation. 
* - Harold
*/

#ifndef HINT_BUFFER_HPP_
#define HINT_BUFFER_HPP_

#include <fixed_types.h>

/*
This is the hint buffer, a lightweight hardware buffer that stores hints (refer to report chapter 5). 
*/
class HintBuffer {
    public:
        // comments for the following functions are left in hint_buffer.cc
        HintBuffer(int size);
        void hint(IntPtr start, IntPtr end);
        bool check(IntPtr addr);
        void unhint(IntPtr addr);
        void printHintBuffer();
        int num_elems();
    private: 
        // How many hints can the buffer hold?
        int buffer_size;
        // How many hints are in the buffer currently?
        int n;
        
        // Hint buffer structure: each entry has start_address, 32-bit size, and valid bits.
        // This makes lookup (in the simulator) O(size), but she'll be right since size is usually small. 
        IntPtr *start_arr;
        IntPtr *end_arr;
        bool *valid_arr; 
};

#endif