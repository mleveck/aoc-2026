#!/bin/bash
# run like: ./run.sh p1 input.txt
part=$1
shift
cd "$(dirname "$0")"
gcc -std=c99 -D_DEFAULT_SOURCE -DDEBUG -Wall -I.. -g $(pkg-config --cflags --libs z3)  -o $part -lm $part.c && ./$part $@
