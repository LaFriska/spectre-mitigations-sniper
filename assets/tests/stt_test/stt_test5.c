#include <stdio.h>
#include <stdlib.h>
#include <sim_api.h>

#define N 100000

// Branch with unrelated variable, and no nested array access.

int main(void){
    srand(1234);
    int array[N];
    for (int i = 0; i < N; i++)
        array[i] = rand() % N;
    int y = 0;
    int x = 10;
    SimRoiStart();
    for(int i = 0; i < N; i++){
        if(x % 10 == 0) x += 1;
        y += array[i];
        x += 11;
    }
    SimRoiEnd();
    printf("checksum y: %d\n", y);
    printf("checksum x: %d\n", x);
}
