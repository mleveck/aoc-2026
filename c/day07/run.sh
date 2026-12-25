#!/bin/bash
# run like: ./run.sh p1 input.txt
part=$1
shift
cd "$(dirname "$0")"
gcc -O3 -std=c99 -D_DEFAULT_SOURCE  -Wall -I.. -g $(pkg-config --cflags --libs z3) -o $part -lm $part.c && ./$part $@
