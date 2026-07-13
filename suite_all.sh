#!/bin/bash

kernels=("bc" "bfs" "cc" "cc_sv" "pr" "pr_spmv" "sssp" "tc")
size=16

for k in "${kernels[@]}"; do
    ./run-benchmark $k $size Baseline 1 Baseline &
    ./run-benchmark $k $size DelayExecute 1 DelayExecute &
    ./run-benchmark $k $size STTExplicitLoads+FSAB 1 STTExplicitLoads+FSAB &
    ./run-benchmark $k $size STTExplicitLoads 1 STTExplicitLoads &
done

wait
