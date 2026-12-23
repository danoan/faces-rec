# The programs that train and measure a cascade, on top of the library in libs/facedetect.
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
CXXFLAGS ?= -O3
export CXXFLAGS
ALL_CXXFLAGS := -std=gnu++14 $(CXXFLAGS) $(WAND) -I. -I$(LIBRARY)/cpp -DPROJECT_ROOT='"$(ROOT)"' -w -Werror=return-type -pthread -MMD -MP

SRC := $(wildcard util/source/*.cpp util/source/*.c features/source/*.cpp trainer/source/*.cpp)
OBJ := $(addprefix build/,$(addsuffix .o,$(SRC))) $(LIBRARY)/build/libfacedetect.a
BIN := $(addprefix build/bin/,detector.out trainer.out featureViewer.out evaluate.out)
TESTS := $(patsubst tests/%.cpp,build/bin/%,$(wildcard tests/test_*.cpp))

all: $(BIN)

$(LIBRARY)/build/libfacedetect.a: library
	@:

library:
	$(MAKE) -C $(LIBRARY)

build/%.o: %
	@mkdir -p $(@D)
	$(CXX) $(ALL_CXXFLAGS) -x c++ -c $< -o $@

build/bin/detector.out: build/viola/source/mainDetector.cpp.o
build/bin/trainer.out: build/viola/source/mainTrainer.cpp.o
build/bin/featureViewer.out: build/viola/source/mainFeatureViewer.cpp.o
build/bin/evaluate.out: build/viola/source/mainEvaluate.cpp.o
$(TESTS): build/bin/%: build/tests/%.cpp.o

$(BIN) $(TESTS): $(OBJ)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -pthread $(filter %.o,$^) $(LIBRARY)/build/libfacedetect.a $(WAND_LIBS) -o $@

test: $(addprefix run-,$(notdir $(TESTS)))
run-%: build/bin/%
	./$<

clean:
	rm -rf build

.PHONY: all test clean library
.SECONDARY:
-include $(shell find build -name '*.d' 2>/dev/null)
