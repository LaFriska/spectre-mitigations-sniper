#include <stdint.h>
#include <stdio.h>

// shint (sub-opcode 0): start_address in %rax, size in %rbx.
// Encoded as: nopl 0x0000acce(%rax,%rbx)
//   low 16 bits of disp32 (0xacce) = magic marker
//   high 16 bits of disp32 (0x0000) = sub-opcode 0 = shint
static inline void shint(uint64_t start_address, uint64_t size)
{
    asm volatile(
        "mov %0, %%rax\n\t"
        "mov %1, %%rbx\n\t"
        "nopl 0x0000acce(%%rax,%%rbx)\n\t"
        :
        : "r"(start_address), "r"(size)
        : "rax", "rbx"
    );
}

// sunhint (sub-opcode 1): start_address in %rax.
// Encoded as: nopl 0x0001acce(%rax)
static inline void sunhint(uint64_t start_address)
{
    asm volatile(
        "mov %0, %%rax\n\t"
        "nopl 0x0001acce(%%rax)\n\t"
        :
        : "r"(start_address)
        : "rax"
    );
}

int main(void)
{
    volatile char buf[64];
    uint64_t start = (uint64_t)&buf[0];
    uint64_t size = sizeof(buf);

    for (int iter = 0; iter < 3; iter++)
    {
        shint(start + iter, size + iter);
        printf("[ACTUAL] shint: start_address=%p, size=%lu\n", (void *) (start + iter), size + iter);
        for (unsigned i = 0; i < sizeof(buf); i++)
            buf[i] = (char)(i + iter);
        sunhint(start + iter);
        printf("[ACTUAL] sunhint: start_address=%p\n", (void *) (start + iter));
    }

    printf("done, buf[0]=%d\n", buf[0]);
    return 0;
}
