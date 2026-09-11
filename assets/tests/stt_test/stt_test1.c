#include <stdio.h>
#include <stdlib.h>
#include <sim_api.h>

#define N 100000

// nested array access with related (tainted) branch

int main(void){
    srand(1234);
    int array[N];
    for (int i = 0; i < N; i++)
        array[i] = rand() % N;
    int y = 0;
    SimRoiStart();
    for(int i = 0; i < N; i++){
        if(y % 10 == 0) y += 1;
        y += array[array[i]];
    }
    SimRoiEnd();
    printf("checksum: %d\n", y);
}
