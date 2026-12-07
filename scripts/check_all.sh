#!/usr/bin/env bash
# check_all.sh - correctness check (owner: Youssef).
# STUB. Planned behaviour (see 02-youssef-waleed.md):
#   for every image in data/tests/ and k in 3 5 7 9:
#     run hpf_seq as the reference,
#     run hpf_omp with 1 2 4 8 threads and hpf_mpi with 1 2 3 4 7 processes,
#     compare each output to the reference, print PASS/FAIL,
#   exit non-zero if anything fails.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
TESTS="$ROOT/data/tests"
OUT="$ROOT/results/check"

echo "check_all.sh: not implemented yet (tests dir: $TESTS, output dir: $OUT)"
exit 1
