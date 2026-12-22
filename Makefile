CXX = g++
#lto: the one big file's code made by several jobs at once (half the build time)
CXXFLAGS = -std=c++23 -O2 -Wall -Wno-sign-compare -flto=8

tai: main.cpp *.h
	$(CXX) $(CXXFLAGS) -o tai main.cpp

test: tai
	./test.sh

.PHONY: test
