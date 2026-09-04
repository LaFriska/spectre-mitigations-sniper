#include <stdio.h>
#include <stdlib.h>
#include <stthint.h>
#include <sim_api.h>

#define N 1024      // small enough to stay resident in L1 (4KB for int array)
#define M 400000

// #define SHINT_LOCALS() do {                                   \
//     void *_shint_top    = __builtin_frame_address(0);          \
//     void *_shint_bottom = alloca(0);                           \
//     shint(_shint_bottom,                                       \
//           (size_t)((char*)_shint_top - (char*)_shint_bottom)); \
// } while (0)

int main(void){
    srand(12345);
    int A[N];
    int B[N];
    int i;
    int sum = 0;
    int idx = 0;
    printf("A=%p B=%p i=%p sum=%p idx=%p\n", (void*)A, (void*)B, (void*)&i, (void*)&sum, (void*)&idx);
    printf("rsp = %p\n", alloca(0));
    
    for(i = 0; i < N; i++){
        A[i] = rand() % N;
        B[i] = i;   // trivial, cache-resident
    }

    SimRoiStart();
    // shint(A, N * sizeof(int));
    // shint(B, N * sizeof(int));
    // shint(&i, sizeof(i));
    // shint(&sum, sizeof(sum));
    // shint(&idx, sizeof(idx));
    for(i = 0; i < M; i++){
        
        if(i % 5 == 0) sum += 2;
        if(i % 6 == 0) sum += 3;
        if(i % 7 == 0) sum += 8;
        if(i % 8 == 0) sum += 10;
        
        // Load 1 (access instruction): fast, L1-resident.
        int secret = A[idx];

        // Data-dependent, hard-to-predict branch: gates the visibility point.
        // Condition depends on the just-loaded (tainted) value, so VP can't
        // advance past it until the load is confirmed safe -- this is exactly
        // the kind of branch STT's threat model is built around.
        if (secret & 1) {
            idx = (idx + 7) % N;
        } else {
            idx = (idx + 13) % N;
        }

        // Load 2 (transmitter candidate): tainted because its address
        // depends on `secret`. Also L1-resident, so under baseline this
        // would issue almost immediately after load 1 -- STT instead
        // holds it until the visibility point clears.
        sum += B[secret];
    }
    SimRoiEnd();

    printf("checksum: %d\n", sum);
    return 0;
}