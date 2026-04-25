CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall

code: main.cpp map.hpp utility.hpp
	$(CXX) $(CXXFLAGS) main.cpp -o code

clean:
	rm -f code

.PHONY: clean
