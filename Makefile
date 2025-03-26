# Makefile for Linear Arrangement GRASP Algorithm

CXX = gcc10-g++
CXXFLAGS = -O2 -std=c++17 -Wall -Wextra
TARGET = linear_arrangement
SRC = linear_arrangement.cpp

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRC)

clean:
	rm -f $(TARGET)

run:
	./linear_arrangement
