#!/usr/bin/env bash
# bench.sh - full timing grid. Owner: Mohammed.
# Runs seq / omp / mpi on 4 image sizes and k = 3,5,7,9, RUNS times each,
# and stores every TIME line in results/raw.csv. Then run scripts/plots.py,
# which takes the median of the runs and writes results/times.csv + charts.
#
# Run from anywhere (after: make && make tests):
#   bash scripts/bench.sh
# Options through environment variables:
#   QUICK=1             only lena + k=3, to check that everything works (~1 min)
#   RUNS=3              runs per configuration (median is taken later)
#   OMP_THREADS="1 2 4 8"   thread counts for hpf_omp
#   MPI_PROCS="1 2 4 8"     process counts for hpf_mpi
#   MPIRUN="mpirun --oversubscribe"   (MPICH: MPIRUN=mpirun)
#   CXX=g++-16          the compiler you built with (only written into machine.txt)
# Works with the old bash 3.2 that ships with macOS.

cd "$(dirname "$0")/.." || exit 1

RUNS=${RUNS:-3}
OMP_THREADS=${OMP_THREADS:-"1 2 4 8"}
MPI_PROCS=${MPI_PROCS:-"1 2 4 8"}
MPIRUN=${MPIRUN:-"mpirun --oversubscribe"}
KS=${KS:-"3 5 7 9"}
IMAGES=${IMAGES:-"data/lena.png data/test.png data/large/4000x3000.png data/large/8000x6000.png"}
if [ "${QUICK:-0}" = 1 ]; then
    IMAGES="data/lena.png"
    KS="3"
fi

RAW=results/raw.csv
TMP=results/out/bench.png   # output image, not needed (results/out/ is ignored by git)
mkdir -p results results/out

# check that everything we need is there before starting a long run
for b in hpf_seq hpf_omp hpf_mpi; do
    [ -x "$b" ] || { echo "missing ./$b - run make first"; exit 1; }
done
for img in $IMAGES; do
    [ -f "$img" ] || { echo "missing $img - run make tests first"; exit 1; }
done

# ---- machine info (goes into the report) ----
{
    echo "date: $(date)"
    echo "host: $(uname -srm)"
    if [ "$(uname)" = Darwin ]; then
        echo "cpu: $(sysctl -n machdep.cpu.brand_string)"
        echo "physical cores: $(sysctl -n hw.physicalcpu)"
        echo "logical cores: $(sysctl -n hw.logicalcpu)"
        echo "perf cores: $(sysctl -n hw.perflevel0.physicalcpu 2>/dev/null)"
        echo "efficiency cores: $(sysctl -n hw.perflevel1.physicalcpu 2>/dev/null)"
        echo "ram GB: $(( $(sysctl -n hw.memsize) / 1073741824 ))"
        echo "os: $(sw_vers -productName) $(sw_vers -productVersion)"
    else
        echo "cpu: $(grep -m1 'model name' /proc/cpuinfo | cut -d: -f2)"
        echo "logical cores: $(nproc)"
        echo "ram: $(free -h | awk '/Mem:/ {print $2}')"
    fi
    echo "compiler (CXX, seq/omp): $(${CXX:-g++} --version 2>&1 | head -1)"
    echo "compiler (mpicxx): $(${MPICXX:-mpicxx} --version 2>&1 | head -1)"
    echo "mpi: $(mpirun --version 2>&1 | head -1)"
    echo "runs per config: $RUNS, omp threads: $OMP_THREADS, mpi procs: $MPI_PROCS"
} > results/machine.txt
cat results/machine.txt
echo

echo "mode,workers,k,w,h,c,ms,run" > "$RAW"
failed=0

# run_cfg "label" command... : runs the command RUNS times and appends each TIME line to raw.csv
run_cfg() {
    label=$1
    shift
    printf '%-40s' "$label"
    r=1
    while [ $r -le "$RUNS" ]; do
        line=$("$@" 2>/dev/null | grep '^TIME' | head -1)
        if [ -z "$line" ]; then
            echo " FAILED: $*"
            failed=$((failed + 1))
            return
        fi
        # "TIME mode=omp workers=8 k=5 ... ms=1.23"  ->  "omp,8,5,...,1.23,<run>"
        csv=$(echo "$line" | sed -e 's/^TIME //' -e 's/[a-z]*=//g' -e 's/ /,/g')
        echo "$csv,$r" >> "$RAW"
        printf ' %10s' "$(echo "$line" | sed 's/.*ms=//')"
        r=$((r + 1))
    done
    echo " ms"
}

start=$(date +%s)
for img in $IMAGES; do
    name=$(basename "$img" .png)
    for k in $KS; do
        # one warm-up run so the first timed run doesn't pay for cold caches
        ./hpf_seq "$img" "$TMP" -k "$k" > /dev/null 2>&1
        run_cfg "seq        $name k=$k" ./hpf_seq "$img" "$TMP" -k "$k"
        for t in $OMP_THREADS; do
            run_cfg "omp t=$t   $name k=$k" ./hpf_omp "$img" "$TMP" -k "$k" -t "$t"
        done
        for p in $MPI_PROCS; do
            run_cfg "mpi np=$p  $name k=$k" $MPIRUN -np "$p" ./hpf_mpi "$img" "$TMP" -k "$k"
        done
    done
done
rm -f "$TMP"

echo
echo "done in $(( $(date +%s) - start )) s, $(( $(wc -l < "$RAW") - 1 )) timings in $RAW, $failed failed"
echo "next: python3 scripts/plots.py"
[ $failed -eq 0 ]
