CXX = g++
CXXFLAGS = -std=c++23 -O2 -Wall -Wno-sign-compare

tai: main.cpp *.h
	$(CXX) $(CXXFLAGS) -o tai main.cpp

test: tai
	./tai -test

.PHONY: test
