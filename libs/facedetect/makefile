# The face detection library. It only needs g++.
#
#   make -j8          build/libfacedetect.a and build/libfacedetect.so, used by the Python package facedetect

CXX ?= g++
CXXFLAGS ?= -O3
ALL_CXXFLAGS := -std=gnu++14 $(CXXFLAGS) -Icpp -fPIC -fvisibility=hidden -w -Werror=return-type -MMD -MP

SRC := cpp/facedetect.cpp $(wildcard cpp/*/source/*.cpp)
OBJ := $(patsubst %,build/%.o,$(SRC))

all: build/libfacedetect.a build/libfacedetect.so

build/%.o: %
	@mkdir -p $(@D)
	$(CXX) $(ALL_CXXFLAGS) -c $< -o $@

build/libfacedetect.a: $(OBJ)
	rm -f $@
	ar rcs $@ $^

build/libfacedetect.so: $(OBJ)
	$(CXX) $(CXXFLAGS) -shared $^ -o $@

clean:
	rm -rf build

.PHONY: all clean
-include $(shell find build -name '*.d' 2>/dev/null)
