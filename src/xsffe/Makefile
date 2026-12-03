
CXX = g++
CXXFLAGS = -Wall -Wextra -O2

OPENCV_CFLAGS = $(shell pkg-config --cflags opencv5)
OPENCV_LIBS = $(shell pkg-config --libs opencv5)

TARGET = xsffe
SOURCE = xsffe.cpp

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CXX) $(CXXFLAGS) $(OPENCV_CFLAGS) $(SOURCE) -o $(TARGET) $(OPENCV_LIBS)

install: $(TARGET)
	cp $(TARGET) ../../bin/

clean:
	rm -f $(TARGET)

.PHONY: all clean install
