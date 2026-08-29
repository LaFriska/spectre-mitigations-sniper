#!/bin/bash

if [ -z "$SNIPER_ROOT" ]; then
    echo "SNIPER_ROOT undefined: please run '. env.sh' in sniper root first" >&2
    exit 1
fi

gcc -g -O0 -no-pie hint_test.c -o t

$SNIPER_ROOT/run-sniper -n 1 --frontend=pin -c gainestown -c rob -c Baseline -- ./t "$@"
