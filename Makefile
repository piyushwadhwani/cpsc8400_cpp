CXX = g++
CXXFLAGS = -O2 -std=c++17 -Wall -Wextra
TARGET = linear_arrangement
SRC = hw4.cpp helper.cpp
HOSTNAME := $(shell hostname)

# Conditional compilation based on hostname
ifeq ($(HOSTNAME), DESKTOP-HC14DMB)
    CXX = g++-13
    CXXFLAGS += -march=native
endif

ifeq ($(HOSTNAME), server2)
    CXX = g++-13
    CXXFLAGS += -flto
endif

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRC)

clean:
	rm -f $(TARGET)

run:
	./linear_arrangement