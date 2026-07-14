#!/bin/sh

kernels="bc bfs cc cc_sv pr pr_spmv sssp tc"
mitigations="Baseline DelayExecute STTExplicitLoads STTExplicitLoads+FSAB"
resultDir="./gapbs_results"

for k in $kernels; do
    for m in $mitigations; do
        echo "./tools/mlpstack.py -d \"$resultDir/$m/$k\" -c cpi -t \"$k-$m\" --pretty"
        ./tools/mlpstack.py \
            -d "$resultDir/$m/$k" \
            -c cpi \
            -t "$k-$m" \
            --pretty &
    done
done

wait
