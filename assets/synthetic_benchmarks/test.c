#include <stdio.h>
#include <stdlib.h>
#include <sim_api.h>

extern int kernel(int* array, int len);

int main(int argc, char *argv[]){
    if(argc < 2) {
        printf("usage: %s <iters>\n", argv[0]);
        return 1;
    }

    int N = atoi(argv[1]);

    srand(1234);
    int *array = (int *)malloc(N * sizeof(int));
    for (int i = 0; i < N; i++)
        array[i] = rand() % N;

    SimRoiStart();
    int sum = kernel(array, N);
    SimRoiEnd();
    printf("result: %i\n", sum);
    free(array);
    return 0;
}