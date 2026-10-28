/**
* This headerfile contains wrappers for shint and sunhint instructions, which are
* ISA-extended STT hinting instructions. For the sole purpose of running Sniper simulations,
* shint and sunhint are implemented as `nopl` instructions, so that benchmarks can run natively
* (shint/sunhint are nops so they just get ignored) as well as in sniper (where the magic number 
* 0xacce tells sniper that it's a hint instruction). 
* 
* Of course, in real hardware, these instructions will need to be encoded in new unused
* binary encodings. 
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
