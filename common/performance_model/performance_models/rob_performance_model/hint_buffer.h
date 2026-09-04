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
        void hint(IntPtr start, uint32_t s);
        bool check(IntPtr addr);
        void unhint(IntPtr addr);
    private: 
        int buffer_size;
        int rr_ptr;
        
        // Hint buffer structure: each entry has start_address, 32-bit size, and valid bits.
        // This makes lookup (in the simulator) O(size), but she'll be right since size is usually small. 
        IntPtr *start_arr;
        uint32_t *size_arr;
        bool *valid_arr; 
        
        
        
};

#endif