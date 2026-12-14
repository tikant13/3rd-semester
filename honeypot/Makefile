CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Iinclude
LIBS = -lssh -lpqxx -lpq

SRC = src/main.cpp src/SSHserver.cpp src/DataBase.cpp
HEADERS = include/SSHserver.h include/DataBase.h

TARGET = build/honeypot

all: $(TARGET)

$(TARGET): $(SRC) $(HEADERS)
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET) $(LIBS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf build

.PHONY: all run clean