#!/bin/bash

kernels=("bc" "bfs" "cc" "cc_sv" "pr" "pr_spmv" "sssp" "tc")
size=12

for k in "${kernels[@]}"; do
    ./bgapbs $k 12 Baseline 1 Baseline &
    ./bgapbs $k 12 DelayExecute 1 DelayExecute &
    ./bgapbs $k 12 STTExplicitLoads+FSAB 1 STTExplicitLoads+FSAB &
    ./bgapbs $k 12 STTExplicitLoads 1 STTExplicitLoads &
done

wait
