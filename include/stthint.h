/**
* This headerfile contains wrappers for shint and sunhint instructions, which are
* ISA-extended STT hinting instructions.
*/

#ifndef H_STTHINT 
#define H_STTHINT

/*
* Hints a memory object.
*/
#define shint(start_address, size) ({               \
    asm volatile (                                  \
        "nopl 0x0000acce(%0, %1, 1)"                \
        :                                           \
        : "r"(start_address), "r"(size)             \
    );                                              \
})

/*
* Wrapper of shint, accepts an end address isntead.
*/
#define shint_e(start_address, end_address) ({                                      \
    shint(start_address, (size_t)((char *) end_address - (char *) start_address));   \
})

#define sunhint(start_address) ({   \
    asm volatile (                  \
        "nopl 0x0001acce(%0)"       \
        :                           \
        : "r"(start_address)        \
    );                              \
})

#endif