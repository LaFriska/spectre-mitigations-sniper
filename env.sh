#!/bin/sh

export SNIPER_ROOT=$(pwd)
#export KMP_AFFINITY=disabled
#export OMP_NUM_THREADS=2
export OMP_THREAD_LIMIT=16
#export OMP_DYNAMIC=false
#unset OMP_PLACES
#unset GOMP_CPU_AFFINITY

#./run-sniper --frontend=pin -c gainestown -c rob -c NoSpecLoad -- ./gapbs/cc -u 1 -n 1
#./run-sniper -n 2 --frontend=pin -c gainestown -c rob -c NoSpecLoad -- ./omp_test
#./run-sniper --frontend=pin -c gainestown -c rob -c STTExplicitLoads -- /bin/ls
#gcc omp_test.c -fopenmp -static -L./lib -o omp_test -lm
# ./bgapbs bfs 4 test 4 STTExplicitLoads+FSAB