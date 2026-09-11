/**
* Hint buffer implementation. 
* - Harold
*/

#ifndef HINT_BUFFER_HPP_
#define HINT_BUFFER_HPP_

#include <fixed_types.h>

class HintBuffer {
    public:
        HintBuffer(int size);
        void hint(IntPtr start, IntPtr end);
        bool check(IntPtr addr);
        void unhint(IntPtr addr);
        void printHintBuffer();
        int num_elems();
    private: 
        int buffer_size;
        int n;
        
        // Hint buffer structure: each entry has start_address, 32-bit size, and valid bits.
        // This makes lookup (in the simulator) O(size), but she'll be right since size is usually small. 
        IntPtr *start_arr;
        IntPtr *end_arr;
        bool *valid_arr; 
        
        
        
};

#endif