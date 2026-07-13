#!/bin/bash

# runs gapbs benchmarks and record fsid data

kernels=("bc" "bfs" "cc" "cc_sv" "pr" "pr_spmv" "sssp" "tc")
size=8

for k in "${kernels[@]}"; do
    ./run-benchmark $k $size fsids 1 STTExplicitLoads -g spectre_mitigation/recordFSIDSequence=true &
done

wait
