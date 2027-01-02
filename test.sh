#!/bin/sh
#Every test, its sections run at once (./tai -test SECTION [i/n]), the long ones in shares: JOBS at a time (each learner takes up to 1 GB), TAI the program.
#Prints each part's failures, then the totals; fails if anything did, or if a part died before its totals
cd "$(dirname "$0")" || exit 1
{
  for s in parse mirror tree code run into explain web api learn lesson sound interrupt net order; do echo "$s"; done
  for i in 1 2 3 4; do echo "translate $i/4"; done
  for i in 1 2 3 4; do echo "sense $i/4"; echo "body $i/4"; echo "feel $i/4"; echo "cause $i/4"; echo "primes $i/4"; echo "everyday $i/4"; echo "lies $i/4"; echo "minds $i/4"; echo "reasons $i/4"; echo "choices $i/4"; echo "costs $i/4"; echo "objects $i/4"; echo "argues $i/4"; echo "tends $i/4"; echo "phrases $i/4"; echo "worth $i/4"; echo "trust $i/4"; echo "raised $i/4"; echo "vouch $i/4"; done
  for i in 1 2 3 4 5 6; do echo "stories $i/6"; done
  for i in 1 2 3 4 5 6 7 8; do echo "say $i/8"; echo "flavor $i/8"; done
  for i in 1 2 3 4 5 6 7 8 9 10 11 12; do echo "world $i/12"; done
} | xargs -P "${JOBS:-4}" -L 1 sh -c 'r=$("${TAI:-./tai}" -test "$@" 2>&1); x=$?; printf "%s\n" "$r" | sed "s|^|[$*] |"; case "$r" in *" passed, "*) ;; *) echo "[$*] FAIL: died before its totals ($x)";; esac' sh |
awk '/ passed, [0-9]+ failed$/ { p += $(NF-3); f += $(NF-1); n++; next } { print }
     END { print n " of 129 parts: " p " passed, " f " failed"; exit (f > 0 || n != 129) }'
