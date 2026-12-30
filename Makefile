CC ?= cc
CXX ?= c++
FLAGS ?= -O2
WARN = -Wall -Wextra -Wpedantic -Wconversion -Werror
.PHONY: all test clean
all: build/stamp-c build/stamp-cpp
build:
	mkdir -p $@
build/stamp-c: c/main.c c/provenance.h c/provenance.c | build
	$(CC) $(CPPFLAGS) $(WARN) $(FLAGS) -std=c11 c/main.c c/provenance.c $(LDFLAGS) -lcrypto -o $@
build/stamp-cpp: cpp/main.cpp cpp/provenance.hpp | build
	$(CXX) $(CPPFLAGS) $(WARN) $(FLAGS) -std=c++17 cpp/main.cpp $(LDFLAGS) -lcrypto -o $@
test: all
	python3 tests/check.py
clean:
	$(RM) build/stamp-c build/stamp-cpp
