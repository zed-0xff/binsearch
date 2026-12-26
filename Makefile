# XXX use 'gmake' on FreeBSD

CXXFLAGS=-std=c++14 -O2
LDFLAGS=-lssl -lcrypto

# Detect platform
UNAME_S := $(shell uname -s)

# Default to g++, but use clang++ on FreeBSD
ifeq ($(UNAME_S),FreeBSD)
    CXX ?= clang++
    CXXFLAGS += -stdlib=libc++
else
    ifeq ($(UNAME_S),Darwin)
        CXX ?= clang++
        OPENSSL_DIR := /opt/homebrew/Cellar/openssl@4/4.1.1
        CXXFLAGS += -I $(OPENSSL_DIR)/include
        LDFLAGS += -L $(OPENSSL_DIR)/lib
    else
        CXX ?= g++
    endif
endif

LD=$(CXX)
OBJS=main.o units.o file_or_dev_size.o hash/lookup3.o hash/vcrc32.o
TARGET=binsearch

all: $(TARGET)

$(TARGET): $(OBJS)
	$(LD) -o $@ $^ $(LDFLAGS)

%.o: %.cpp finder.hpp units.hpp reader.hpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Clean target for removing generated files
clean:
	rm -f $(OBJS) $(TARGET)

# Phony targets
.PHONY: all clean

