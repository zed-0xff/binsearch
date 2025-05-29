# XXX use 'gmake' on FreeBSD

CXXFLAGS=-std=c++11 -O2

# Detect platform
UNAME_S := $(shell uname -s)

# Default to g++, but use clang++ on FreeBSD
ifeq ($(UNAME_S),FreeBSD)
    CXX ?= clang++
    CXXFLAGS += -stdlib=libc++
else
    CXX ?= g++
endif

LD=$(CXX)
LDFLAGS=-lssl -lcrypto
OBJS=main.o units.o hash/lookup3.o hash/vcrc32.o
TARGET=binsearch

all: $(TARGET)

$(TARGET): $(OBJS)
	$(LD) -o $@ $^ $(LDFLAGS)

%.o: %.cpp finder.hpp units.hpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Clean target for removing generated files
clean:
	rm -f $(OBJS) $(TARGET)

# Phony targets
.PHONY: all clean

