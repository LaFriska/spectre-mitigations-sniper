#!/bin/sh

# IMPORTANT NOTE: This file needs to be sourced before compiling sniper by running `make`
# or before running any scripts in this project. This is because scripts need to know the
# location of sniper root, which should be the path to the directory of this script. 

export SNIPER_ROOT=$(pwd)
export PARSEC_ROOT=$SNIPER_ROOT/parsec
export PARSEC_DEPS=$PARSEC_ROOT/parsec-deps
export OMP_THREAD_LIMIT=16
export PATH=$SNIPER_ROOT/spectre-research-scripts:$PATH
export PATH="$PARSEC_DEPS/root/usr/bin:$PATH"
export NTHREADS=1 # for parsec

# Set up GAP kernels and parsec apps.
export kernels="bc bfs cc cc_sv pr pr_spmv sssp tc"
export apps="blackscholes bodytrack facesim ferret fluidanimate freqmine raytrace swaptions vips x264"
