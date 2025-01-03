CXX=g++
CXXFLAGS=-std=c++11 -O2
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

