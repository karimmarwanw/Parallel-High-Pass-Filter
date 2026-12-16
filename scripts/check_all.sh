#!/usr/bin/env bash
# check_all.sh - correctness check. Owner: Youssef.
# Compares hpf_omp and hpf_mpi with hpf_seq on every image in data/tests.
# Run: make, then  bash scripts/check_all.sh

cd "$(dirname "$0")/.."
# --oversubscribe is for Open MPI. With MPICH run: MPIRUN=mpirun bash scripts/check_all.sh
MPIRUN=${MPIRUN:-"mpirun --oversubscribe"}
OUT=results/check
mkdir -p $OUT
pass=0
fail=0

# check "name" command...  : runs the command, then compares its output with seq.png
check() {
    name=$1
    shift
    rm -f $OUT/par.png # so an old output can't pass by mistake
    if "$@" > /dev/null && [ -f $OUT/par.png ] && ./compare $OUT/seq.png $OUT/par.png > /dev/null; then
        echo "PASS $name"
        pass=$((pass + 1))
    else
        echo "FAIL $name   ->  $*"
        fail=$((fail + 1))
    fi
}

for img in data/tests/*.png; do
    for k in 3 5 7 9; do
        rm -f $OUT/seq.png
        ./hpf_seq $img $OUT/seq.png -k $k > /dev/null
        for t in 1 2 4 8; do
            check "omp t=$t k=$k $img" ./hpf_omp $img $OUT/par.png -k $k -t $t
        done
        for p in 1 2 3 4 7; do
            check "mpi p=$p k=$k $img" $MPIRUN -np $p ./hpf_mpi $img $OUT/par.png -k $k
        done
    done
done

echo "PASS: $pass  FAIL: $fail"
[ $fail -eq 0 ] && [ $pass -gt 0 ]
