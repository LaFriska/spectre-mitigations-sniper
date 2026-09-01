#!/bin/sh

gcc -I$SNIPER_ROOT/include -O0 -g -no-pie test.c -o t