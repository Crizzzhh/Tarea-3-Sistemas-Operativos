CXX = g++
CXXFLAGS = -Wall -Wextra -std=c++17
LDLIBS = -lpthread
FUENTES = $(wildcard src/*.cpp)

simulador: $(FUENTES) $(wildcard src/*.h)
	$(CXX) $(CXXFLAGS) -o simulador $(FUENTES) $(LDLIBS)

clean:
	rm -f simulador
