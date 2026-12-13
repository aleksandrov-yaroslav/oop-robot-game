CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -pedantic -O2

SRC_DIRS     := $(wildcard src/*)
SOURCES      := $(foreach d,$(SRC_DIRS),$(wildcard $(d)/*.cpp))
GAME_OBJECTS := $(patsubst %.cpp,build/obj/%.o,$(SOURCES) main.cpp)
SFML_CFLAGS  := $(shell pkg-config --cflags sfml-graphics 2>/dev/null)
SFML_LIBS    := $(shell pkg-config --libs sfml-graphics 2>/dev/null || echo -lsfml-graphics -lsfml-window -lsfml-system)

all: build/game

build/game: $(GAME_OBJECTS)
	$(CXX) $(GAME_OBJECTS) -o $@ $(SFML_LIBS)

build/obj/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -Isrc $(SFML_CFLAGS) -MMD -MP -c $< -o $@

run: build/game
	./build/game

build/tests: tests/tests.cpp $(SOURCES)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -Itests/stubs -Isrc tests/tests.cpp $(SOURCES) -o $@

test: build/tests
	./build/tests

clean:
	rm -rf build

-include $(GAME_OBJECTS:.o=.d)

.PHONY: all run test clean
