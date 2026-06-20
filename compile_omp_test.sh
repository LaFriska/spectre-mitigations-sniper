#!/bin/sh
gcc omp_test.c -o omp_test -static -I./include -fopenmp
