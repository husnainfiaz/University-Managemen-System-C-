CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic
LDLIBS = -lsqlite3
ums: main.cpp
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDLIBS)
test: ums
	python3 tests/smoke.py
clean:
	rm -f ums
.PHONY: test clean
