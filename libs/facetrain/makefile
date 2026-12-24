# The training library, on top of facedetect. It only needs g++.
#
#   make -j8          build/libfacetrain.a, for apps/training, and build/libfacetrain.so, for the Python package

CXX ?= g++
DETECT := ../facedetect
CXXFLAGS ?= -O3
ALL_CXXFLAGS := -std=gnu++14 $(CXXFLAGS) -Icpp -I$(DETECT)/cpp -fPIC -pthread -fvisibility=hidden -w -Werror=return-type -MMD -MP

SRC := cpp/facetrain.cpp $(wildcard cpp/*/source/*.cpp)
OBJ := $(patsubst %,build/%.o,$(SRC))

all: build/libfacetrain.a build/libfacetrain.so

build/%.o: %
	@mkdir -p $(@D)
	$(CXX) $(ALL_CXXFLAGS) -c $< -o $@

build/libfacetrain.a: $(OBJ)
	rm -f $@
	ar rcs $@ $^

$(DETECT)/build/libfacedetect.a: detect
	@:

detect:
	$(MAKE) -C $(DETECT)

build/libfacetrain.so: $(OBJ) $(DETECT)/build/libfacedetect.a
	$(CXX) $(CXXFLAGS) -shared -pthread $(OBJ) $(DETECT)/build/libfacedetect.a -o $@

clean:
	rm -rf build

.PHONY: all clean detect
-include $(shell find build -name '*.d' 2>/dev/null)
