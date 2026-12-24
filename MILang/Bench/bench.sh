#!/bin/bash
# Speed tests: each program in MILang and Python, best of 3 runs, pinned to CPU 0
#   mivm = running a binary compiled by milc, mirun = compiling and running
#   Build first: g++ -std=c++20 -O2 -o milc milc.cpp (same for mivm, mirun)
#   Usage (from anywhere): Bench/bench.sh
D=$(cd "$(dirname "$0")" && pwd); R=$(dirname "$D"); T=$(mktemp -d)
best() { local b=999; for r in 1 2 3; do local s=$(date +%s.%N); taskset -c 0 "$@" > $T/out.txt; local e=$(date +%s.%N); b=$(echo "t=$e-$s; if (t<$b) t else $b" | bc -l); done; printf "%.3f" $b; }
printf "%-10s %7s %7s %7s %8s\n" bench mivm mirun python speedup
for f in $D/*.mi; do n=$(basename $f .mi)
  $R/milc $f $T/$n.bin || { echo "$n: compile failed"; continue; }
  mt=$(best $R/mivm $T/$n.bin); mo=$(cat $T/out.txt)
  rt=$(best $R/mirun $f); ro=$(cat $T/out.txt)
  pt=$(best python3 $D/$n.py); po=$(cat $T/out.txt)
  [ "$mo" == "$po" ] && [ "$ro" == "$po" ] || echo "$n: OUTPUT DIFFERS FROM PYTHON"
  printf "%-10s %7s %7s %7s %7.2fx\n" $n $mt $rt $pt $(echo "$pt/$rt" | bc -l)
done
rm -rf $T
