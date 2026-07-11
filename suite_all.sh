#!/bin/bash

kernels=("bc" "bfs" "cc" "cc_sv" "pr" "pr_spmv" "sssp" "tc")
size=12

for k in "${kernels[@]}"; do
    ./run-benchmark $k 10 Baseline 1 Baseline &
    ./run-benchmark $k 10 DelayExecute 1 DelayExecute &
    ./run-benchmark $k 10 STTExplicitLoads+FSAB 1 STTExplicitLoads+FSAB &
    ./run-benchmark $k 10 STTExplicitLoads 1 STTExplicitLoads &
done

wait
