CXX ?= g++
CXXFLAGS ?= -std=c++20 -Wall -Wextra -Wpedantic -Werror
CPPFLAGS ?= -Iinclude

.PHONY: all clean test

all: struct_io

struct_io: struct_io.cpp include/struct_io.hpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -o $@ struct_io.cpp

test: struct_io
	./struct_io

clean:
	rm -f struct_io record.bin
