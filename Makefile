# Parallel High Pass Filter (C++) - build all three versions.
#   make          -> hpf_seq hpf_omp hpf_mpi
#   make seq|omp|mpi
#   make tests    -> compare + the test images in data/tests and data/large
#   make clean
#
# macOS: Apple's g++ is clang and has no OpenMP. Install GCC with Homebrew
# and run e.g.  make CXX=g++-14   (MPI: brew install open-mpi, uses mpicxx).

CXX      ?= g++
MPICXX   ?= mpicxx
CXXFLAGS ?= -O2 -Wall -std=c++17
LDLIBS    = -lm

# macOS: Homebrew GCC can't find the system headers (wchar.h ...) without the SDK path
ifeq ($(shell uname),Darwin)
CXXFLAGS += -isysroot $(shell xcrun --show-sdk-path)
endif

SRC    = src
COMMON = $(SRC)/common.cpp
HDRS   = $(SRC)/common.h

.PHONY: all seq omp mpi tests clean

all: seq omp mpi compare

seq: hpf_seq
omp: hpf_omp
mpi: hpf_mpi

hpf_seq: $(SRC)/hpf_seq.cpp $(COMMON) $(HDRS)
	$(CXX) $(CXXFLAGS) -o $@ $(SRC)/hpf_seq.cpp $(COMMON) $(LDLIBS)

hpf_omp: $(SRC)/hpf_omp.cpp $(COMMON) $(HDRS)
	$(CXX) $(CXXFLAGS) -fopenmp -o $@ $(SRC)/hpf_omp.cpp $(COMMON) $(LDLIBS)

hpf_mpi: $(SRC)/hpf_mpi.cpp $(COMMON) $(HDRS)
	$(MPICXX) $(CXXFLAGS) -o $@ $(SRC)/hpf_mpi.cpp $(COMMON) $(LDLIBS)

compare: $(SRC)/compare.cpp $(COMMON) $(HDRS)
	$(CXX) $(CXXFLAGS) -o $@ $(SRC)/compare.cpp $(COMMON) $(LDLIBS)

make_tests: $(SRC)/make_tests.cpp $(COMMON) $(HDRS)
	$(CXX) $(CXXFLAGS) -o $@ $(SRC)/make_tests.cpp $(COMMON) $(LDLIBS)

tests: compare make_tests
	mkdir -p data/tests data/large
	./make_tests

clean:
	rm -f hpf_seq hpf_omp hpf_mpi compare make_tests
