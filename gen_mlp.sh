#!/bin/bash

kernels=("bc" "bfs" "cc" "cc_sv" "pr" "pr_spmv" "sssp" "tc")
mitigations=("Baseline" "DelayExecute" "STTExplicitLoads" "STTExplicitLoads+FSAB")
resultDir=./saved_results/results-13-july-2026

for k in "${kernels[@]}"; do
    for m in "${mitigations[@]}"; do
        command="./tools/mlpstack.py -d $resultDir/$m/$k -c cpi -t $k-$m --pretty"
        echo $command
        $command &
    done
done

wait
