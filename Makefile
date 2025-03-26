# Makefile for Linear Arrangement GRASP Algorithm

CXX = g++
CXXFLAGS = -O2 -std=c++17 -Wall -Wextra
TARGET = linear_arrangement
SRC = hw4.cpp helper.cpp

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRC)

clean:
	rm -f $(TARGET)

run:
	./linear_arrangement
