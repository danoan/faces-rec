# The programs that train and measure a cascade, on top of the libraries facetrain and facedetect, in libs.
# Needs g++ and the ImageMagick 6 MagickWand headers (Debian/Ubuntu: libmagickwand-dev).
#
#   make -j8          programs in build/bin
#   make -j8 test     build and run the tests

CXX ?= g++
WAND := $(shell pkg-config --cflags MagickWand)
WAND_LIBS := $(shell pkg-config --libs MagickWand)
ifeq ($(strip $(WAND_LIBS)),)
$(error MagickWand was not found by pkg-config. Install libmagickwand-dev)
endif

ROOT := $(abspath ../..)
LIBRARY := $(ROOT)/libs/facedetect
TRAIN := $(ROOT)/libs/facetrain
LIBS := $(TRAIN)/build/libfacetrain.a $(LIBRARY)/build/libfacedetect.a
CXXFLAGS ?= -O3
export CXXFLAGS
ALL_CXXFLAGS := -std=gnu++14 $(CXXFLAGS) $(WAND) -I. -I$(TRAIN)/cpp -I$(LIBRARY)/cpp -DPROJECT_ROOT='"$(ROOT)"' -w -Werror=return-type -pthread -MMD -MP

SRC := $(wildcard util/source/*.cpp util/source/*.c)
OBJ := $(addprefix build/,$(addsuffix .o,$(SRC))) $(LIBS)
BIN := $(addprefix build/bin/,detector trainer featureViewer evaluate)
TESTS := $(patsubst tests/%.cpp,build/bin/%,$(wildcard tests/test_*.cpp))

all: $(BIN)

$(LIBS): libraries
	@:

libraries:
	$(MAKE) -C $(TRAIN)

build/%.o: %
	@mkdir -p $(@D)
	$(CXX) $(ALL_CXXFLAGS) -x c++ -c $< -o $@

build/bin/detector: build/viola/source/mainDetector.cpp.o
build/bin/trainer: build/viola/source/mainTrainer.cpp.o
build/bin/featureViewer: build/viola/source/mainFeatureViewer.cpp.o
build/bin/evaluate: build/viola/source/mainEvaluate.cpp.o
$(TESTS): build/bin/%: build/tests/%.cpp.o

$(BIN) $(TESTS): $(OBJ)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -pthread $(filter %.o,$^) $(LIBS) $(WAND_LIBS) -o $@

test: $(addprefix run-,$(notdir $(TESTS)))
run-%: build/bin/%
	./$<

clean:
	rm -rf build

.PHONY: all test clean libraries
.SECONDARY:
-include $(shell find build -name '*.d' 2>/dev/null)
