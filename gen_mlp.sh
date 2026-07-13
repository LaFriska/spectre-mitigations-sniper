#!/bin/bash

kernels=("bc" "bfs" "cc" "cc_sv" "pr" "pr_spmv" "sssp" "tc")

for k in "${kernels[@]}"; do
    ./tools/mlpstack.py -d ./gapbs_results/Baseline/$k -c cpi &
    ./tools/mlpstack.py -d ./gapbs_results/DelayExecute/$k -c cpi &
    ./tools/mlpstack.py -d ./gapbs_results/STTExplicitLoads/$k -c cpi &
    ./tools/mlpstack.py -d ./gapbs_results/STTExplicitLoads+FSAB/$k -c cpi &
done

wait
