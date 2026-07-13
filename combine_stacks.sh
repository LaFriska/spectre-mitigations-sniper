#!/bin/bash

if [ -z $2 ]; then
    echo "usage: ./combine_stacks <src> <dst>"
    exit
fi

r=$1
d=$2
targetImgName="mlp-stack-total-cpiformat-cpi-graph-pretty.png"
kernels=("bc" "bfs" "cc" "cc_sv" "pr" "pr_spmv" "sssp" "tc")

mkdir -p $d

for k in "${kernels[@]}"; do
    montage $r/Baseline/$k/$targetImgName \
            $r/DelayExecute/$k/$targetImgName \
            $r/STTExplicitLoads/$k/$targetImgName \
            $r/STTExplicitLoads+FSAB/$k/$targetImgName \
            -tile 2x2 -geometry 1200x1200+30+30 $d/$k-all-stacks.png
done

cd $d
img2pdf *.png -o combined.pdf