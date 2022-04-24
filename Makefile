CXX			= g++ -std=c++17
CXXFLAGS	= -g -Wall -pedantic
LDFLAGS		= -lstdc++fs
SOURCES	:= $(wildcard src/*.cpp)
HEADERS := $(wildcard src/*.hpp)
OBJECTS	:= $(patsubst src/%.cpp, build/%.o, $(SOURCES))
DEPENDS := $(patsubst src/%.cpp,build/%.d,$(SOURCES))
OUTFILE = test

.DEFAULT_GOAL := all
SHELL=/bin/sh

#execute even if files with this name exist in src directory
.PHONY: all clean

all: compile doc

clean:
	rm -f $(OUTFILE)
	rm -r build

run:
	./$(OUTFILE)

compile: $(OBJECTS)
	mkdir -p build
	$(CXX) $^ $(LDFLAGS) -o $(OUTFILE)


-include $(DEPENDS)

build/%.o: src/%.cpp Makefile
	mkdir -p build
	$(CXX) $(CXXFLAGS) -MD -MP -c $< -o $@
