# See LICENSE.txt for license details.

# Note from Harold: this Makefile had been modified for STTHint, which now includes $SNIPER_ROOT/include, containing 
# Sniper ROI and also STTHint instructions. We also link Sniper library to it for Sniper ROI. We compile with -g and -no-pie
# enabled in order to handle instruction blame (mapping addresses to line of code).

CXX_FLAGS += -std=c++11 -O3 -Wall -static -I$(SNIPER_ROOT)/include -L$(SNIPER_ROOT)/lib -lm -g -no-pie
PAR_FLAG = -fopenmp
SERIAL = 1 # this project does not do multi threading

ifneq (,$(findstring icpc,$(CXX)))
	PAR_FLAG = -openmp
endif

ifneq (,$(findstring sunCC,$(CXX)))
	CXX_FLAGS = -std=c++11 -xO3 -m64 -xtarget=native
	PAR_FLAG = -xopenmp
endif

ifneq ($(SERIAL), 1)
	CXX_FLAGS += $(PAR_FLAG)
endif

KERNELS = bc bfs cc cc_sv pr pr_spmv sssp tc
SUITE = $(KERNELS) converter

.PHONY: all
all: $(SUITE)

% : src/%.cc src/*.h
	$(CXX) $(CXX_FLAGS) $< -o $@

# assembly for static analysis of binary
%.S: src/%.cc
	$(CXX) $(CXX_FLAGS) -S $< -o $@

# Testing
include test/test.mk

# Benchmark Automation
include benchmark/bench.mk


.PHONY: clean
clean:
	rm -f $(SUITE) test/out/*
