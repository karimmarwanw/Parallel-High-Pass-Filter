# Parallel High Pass Filter - build all three versions.
#   make          -> hpf_seq hpf_omp hpf_mpi
#   make seq|omp|mpi
#   make clean

CC      = gcc
MPICC  ?= mpicc
CFLAGS ?= -O2 -Wall -Wextra
LDLIBS  = -lm

SRC    = src
COMMON = $(SRC)/common.c
HDRS   = $(SRC)/common.h

.PHONY: all seq omp mpi clean

all: seq omp mpi

seq: hpf_seq
omp: hpf_omp
mpi: hpf_mpi

hpf_seq: $(SRC)/hpf_seq.c $(COMMON) $(HDRS)
	$(CC) $(CFLAGS) -o $@ $(SRC)/hpf_seq.c $(COMMON) $(LDLIBS)

hpf_omp: $(SRC)/hpf_omp.c $(COMMON) $(HDRS)
	$(CC) $(CFLAGS) -fopenmp -o $@ $(SRC)/hpf_omp.c $(COMMON) $(LDLIBS)

hpf_mpi: $(SRC)/hpf_mpi.c $(COMMON) $(HDRS)
	$(MPICC) $(CFLAGS) -o $@ $(SRC)/hpf_mpi.c $(COMMON) $(LDLIBS)

clean:
	rm -f hpf_seq hpf_omp hpf_mpi
