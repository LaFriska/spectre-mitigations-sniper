#include <stdio.h>
#include <stdint.h>
#include <sim_api.h>

int main(void)
{
    printf("SimInSimulator before ROI: %d\n", SimInSimulator());

    volatile uint64_t a = 2;

    SimRoiStart();

    for (uint64_t i = 0; i < 1000ULL; i++) {
        a += i * 2 + 3;
    }

    SimRoiEnd();

    printf("a = %llu\n", (unsigned long long)a);
    return 0;
}