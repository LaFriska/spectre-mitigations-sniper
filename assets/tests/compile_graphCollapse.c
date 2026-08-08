#!/bin/sh

if [ -z "$SNIPER_ROOT" ]; then
    echo "SNIPER_ROOT undefined: please run '. env.sh' in sniper root first" >&2
    exit 1
fi

gcc graphCollapse.c -O3 -I$SNIPER_ROOT/include -o graphCollapse
gcc graphCollapse.c -O3 -S -I$SNIPER_ROOT/include -o graphCollapse.s
