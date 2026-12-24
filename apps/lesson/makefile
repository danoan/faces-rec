# The lesson about how the detector is trained: docs/lesson, a page that runs the C++ code in the browser.
#	make		compiles the code of the lesson for this computer
#	make test	tests it, and that docs/lesson/lesson.js gives the same answers. Also needs node
#	make page	makes docs/lesson/lesson.js and docs/lesson/code.js again. Needs Emscripten (em++)

DETECT := ../../libs/facedetect
TRAIN := ../../libs/facetrain
PAGE := ../../docs/lesson

CXX ?= g++
CXXFLAGS ?= -O3
EMCC ?= em++
PYTHON ?= python3

# facetrain.cpp and facedetect.cpp are the C interfaces, that the lesson does not use
SRC := $(wildcard cpp/*.cpp) $(wildcard $(DETECT)/cpp/*/source/*.cpp) $(wildcard $(TRAIN)/cpp/*/source/*.cpp)
HEADERS := $(wildcard cpp/*.h) $(wildcard $(DETECT)/cpp/*/headers/*.h) $(wildcard $(TRAIN)/cpp/*/headers/*.h)
FLAGS := -std=gnu++14 -Icpp -I$(DETECT)/cpp -I$(TRAIN)/cpp -w -Werror=return-type
OBJ := $(patsubst ../../%,build/%.o,$(patsubst cpp/%,build/lesson/%.o,$(SRC)))

build/liblesson.so: $(OBJ)
	$(CXX) $(CXXFLAGS) -shared -pthread $^ -o $@

build/lesson/%.o: cpp/% $(HEADERS)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(FLAGS) -fPIC -pthread -fvisibility=hidden -c $< -o $@

build/libs/%.o: ../../libs/% $(HEADERS)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(FLAGS) -fPIC -pthread -fvisibility=hidden -c $< -o $@

# The cascade of drawings that the page starts with. The page can train the same one
build/drawings: build/liblesson.so
	$(PYTHON) -c "import ctypes; l=ctypes.CDLL('build/liblesson.so'); assert l.lesson_train_cascade(1)>0 and l.lesson_save(0,b'$@')==0"

page: $(PAGE)/lesson.js $(PAGE)/code.js

# A single file, so that the page also opens with a double click, without a server
$(PAGE)/lesson.js: $(SRC) $(HEADERS) build/drawings makefile
	@mkdir -p $(@D)
	$(EMCC) -O3 $(FLAGS) -fwasm-exceptions $(SRC) -o $@ \
		-sMODULARIZE -sEXPORT_NAME=createLesson -sSINGLE_FILE -sENVIRONMENT=web,worker,node -sALLOW_MEMORY_GROWTH \
		-sEXPORTED_RUNTIME_METHODS=FS,HEAPU8,HEAPF64,stringToNewUTF8 \
		--embed-file build/drawings@/drawings --embed-file $(DETECT)/facedetect/data/cascade_lfw_sun_24x24@/faces

$(PAGE)/code.js: extract_code.py $(SRC) $(HEADERS)
	@mkdir -p $(@D)
	$(PYTHON) extract_code.py > $@

# With -j2, both parts at the same time
test: test-TestLesson test-TestPage

test-TestLesson test-TestPage: test-%: build/liblesson.so build/drawings facedetect
	$(PYTHON) -m unittest discover -s tests -k $*

# The tests compare with it
facedetect:
	$(MAKE) -C $(DETECT)

clean:
	rm -rf build

.PHONY: page test test-TestLesson test-TestPage facedetect clean
.DELETE_ON_ERROR:
