CXX = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -O2

TARGET = pcx_recover
SOURCE = pcx_recover.cpp

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SOURCE)

clean:
	rm -f $(TARGET) pcx_parser *.bmp *.ppm *.raw

.PHONY: all clean
