CXX = g++
#lto: the one big file's code made by several jobs at once (half the build time)
#ggc: the compiler lets go of what it's done with sooner, or it takes over 4.5 GB
CXXFLAGS = -std=c++23 -O2 -Wall -Wno-sign-compare -flto=8 --param ggc-min-expand=15 --param ggc-min-heapsize=262144

tai: main.cpp *.h
	$(CXX) $(CXXFLAGS) -o tai main.cpp

test: tai
	./test.sh

.PHONY: test
