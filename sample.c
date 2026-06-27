// bench_input.c
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define N 4096
#define ROUNDS 64

typedef struct {
    uint32_t key;
    uint32_t value;
} Pair;

static uint32_t xorshift32(uint32_t *state)
{
    uint32_t x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

static int cmp_pair(const void *a, const void *b)
{
    const Pair *pa = (const Pair *)a;
    const Pair *pb = (const Pair *)b;

    if (pa->key < pb->key) return -1;
    if (pa->key > pb->key) return 1;
    return 0;
}

static uint64_t hash_mix(uint64_t x)
{
    x ^= x >> 33;
    x *= 0xff51afd7ed558ccdULL;
    x ^= x >> 33;
    x *= 0xc4ceb9fe1a85ec53ULL;
    x ^= x >> 33;
    return x;
}

static void fill_pairs(Pair *pairs, size_t n, uint32_t seed)
{
    uint32_t state = seed;

    for (size_t i = 0; i < n; i++) {
        pairs[i].key = xorshift32(&state);
        pairs[i].value = xorshift32(&state) ^ (uint32_t)i;
    }
}

static uint64_t compute_kernel(Pair *pairs, size_t n)
{
    uint64_t acc = 0;

    for (int round = 0; round < ROUNDS; round++) {
        for (size_t i = 0; i < n; i++) {
            uint64_t x = pairs[i].key;
            uint64_t y = pairs[(i * 17 + round) % n].value;

            if ((x ^ y) & 1) {
                acc += hash_mix(x + y + round);
            } else {
                acc ^= hash_mix((x << 1) ^ y ^ round);
            }

            pairs[i].value = (uint32_t)(acc ^ (acc >> 32));
        }
    }

    return acc;
}

static uint64_t prefix_scan(uint32_t *arr, size_t n)
{
    uint64_t total = 0;

    for (size_t i = 0; i < n; i++) {
        total += arr[i];
        arr[i] = (uint32_t)(total ^ (total >> 16));
    }

    return total;
}

int main(void)
{
    Pair *pairs = malloc(sizeof(Pair) * N);
    uint32_t *array = malloc(sizeof(uint32_t) * N);

    if (!pairs || !array) {
        fprintf(stderr, "allocation failed\n");
        free(pairs);
        free(array);
        return 1;
    }

    fill_pairs(pairs, N, 0x12345678);

    for (size_t i = 0; i < N; i++) {
        array[i] = pairs[i].key ^ pairs[i].value;
    }

    qsort(pairs, N, sizeof(Pair), cmp_pair);

    uint64_t a = compute_kernel(pairs, N);
    uint64_t b = prefix_scan(array, N);

    printf("checksum: %llu\n", (unsigned long long)(a ^ b));

    free(pairs);
    free(array);

    return 0;
}
