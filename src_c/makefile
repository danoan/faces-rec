# Builds everything into build/. Needs g++ and the ImageMagick 6 MagickWand headers
# (Debian/Ubuntu: libmagickwand-dev).
#
#   make -j8          programs in build/bin
#   make -j8 test     build and run the tests
#
# The CUDA trainer (trainer/source/*.cu) is not built: it computes the old
# unnormalised features and has not been ported to the current ones.

CXX ?= g++
WAND := $(shell pkg-config --cflags MagickWand)
WAND_LIBS := $(shell pkg-config --libs MagickWand)
ifeq ($(strip $(WAND_LIBS)),)
$(error MagickWand was not found by pkg-config. Install libmagickwand-dev)
endif

ROOT := $(abspath ..)
CXXFLAGS ?= -O3
ALL_CXXFLAGS := -std=gnu++14 $(CXXFLAGS) $(WAND) -DPROJECT_ROOT='"$(ROOT)"' -w -Werror=return-type -pthread -MMD -MP

SRC := $(addprefix util/source/,basic.cpp log.cpp config.cpp directory.cpp drawFeature.cpp image.c) \
       $(addprefix feature/source/,maskBlock.cpp mask.cpp featureMask.cpp featureFactory.cpp facesFeatureFactory.cpp \
         maskDiagonalFactory.cpp maskThreeVerticalFactory.cpp maskThreeHorizontalFactory.cpp \
         maskTwoVerticalFactory.cpp maskTwoHorizontalFactory.cpp) \
       $(addprefix classifier/source/,cascadeClassifier.cpp classifier.cpp integralImage.cpp) \
       $(addprefix detector/source/,detector.cpp subwindowGenerator.cpp) \
       $(addprefix trainer/source/,classificationTable.cpp stageRates.cpp trainer.cpp trainerSetCrop.cpp \
         trainerSetStatic.cpp trainingImage.cpp trainingImageDescriptor.cpp trainingSet.cpp)

OBJ := $(addprefix build/,$(addsuffix .o,$(SRC)))
BIN := $(addprefix build/bin/,detector.out trainer.out featureViewer.out evaluate.out)
TESTS := $(patsubst tests/%.cpp,build/bin/%,$(wildcard tests/test_*.cpp))

all: $(BIN)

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
	$(CXX) $(CXXFLAGS) -pthread $^ $(WAND_LIBS) -o $@

test: $(addprefix run-,$(notdir $(TESTS)))
run-%: build/bin/%
	./$<

clean:
	rm -rf build

.PHONY: all test clean
.SECONDARY:
-include $(shell find build -name '*.d' 2>/dev/null)
