#!/bin/sh

# IMPORTANT NOTE: This file needs to be sourced before compiling sniper by running `make`
# or before running any scripts in this project. This is because scripts need to know the
# location of sniper root, which should be the path to the directory of this script. 

# $SNIPER_ROOT set to the repository root, this is necessary to compile Sniper
# and for some scripts to find the root location.
export SNIPER_ROOT=$(pwd)

# PARSEC_ROOT needs to be set to the root directory of the PARSEC benchmark set
# This is needed for configure-parsec script to find the location of PARSEC.
export PARSEC_ROOT=$SNIPER_ROOT/parsec

# PARSEC_DEPS is the location to locally resolve parsec dependencies.
export PARSEC_DEPS=$PARSEC_ROOT/parsec-deps

# Set OpenMP threat limit
export OMP_THREAD_LIMIT=16

# Adds spectre-research-scripts to the environment path, so scripts can be run directly.
export PATH=$SNIPER_ROOT/spectre-research-scripts:$PATH

# Adds parsec dependencies binaries to the path, used to run PARSEC apps.
export PATH="$PARSEC_DEPS/root/usr/bin:$PATH"

# Set number of threads used for PARSEC workloads to 1.
export NTHREADS=1

# Set up GAP kernels and parsec apps.
export kernels="bc bfs cc cc_sv pr pr_spmv sssp tc"
export apps="blackscholes bodytrack facesim ferret fluidanimate freqmine raytrace swaptions vips x264"
