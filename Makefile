CXX="C:\Program Files\CodeBlocks\MinGW\bin\g++.exe"
CXXFLAGS=-g -O2 -Wall -Wextra -I.
TARGET=gravity_simulator
SRC=gravity_simulator.cpp

all: $(TARGET)

$(TARGET): $(SRC) rlutil.h
	$(CXX) $(CXXFLAGS) -o $(TARGET).exe $(SRC)

clean:
	del $(TARGET).exe
