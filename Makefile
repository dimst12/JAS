CXX = g++

CXXFLAGS = -std=c++17 -Wall -Wextra -O2

OPENCV_CFLAGS = $(shell pkg-config --cflags opencv4)
OPENCV_LIBS   = $(shell pkg-config --libs opencv4)

TARGET = ahash_demo

SRCS = main.cpp

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) $(OPENCV_CFLAGS) $(SRCS) -o $(TARGET) $(OPENCV_LIBS)

clean:
	rm -f $(TARGET)

.PHONY: all clean
