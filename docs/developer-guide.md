# Developer guide

## The code

| Folder of `apps/training` | What it has |
|---|---|
| `viola/source` | the `main` of each program |
| `util` | options, logs, reading and drawing images |
| `tests` | the tests |
| `config` | settings files |
| `prepare_dataset.py` | makes the folders of images |

| Library | What it has |
|---|---|
| `libs/facedetect/cpp` | the detector: `base`, `feature`, `classifier` and `detector` |
| `libs/facetrain/cpp` | the training: `features`, the list of every feature, and `trainer`, with AdaBoost, the stages and the choice of images |

The libraries have no dependencies, do not read files, print nothing and have no global options. Anything that needs
ImageMagick, the command line or the logs goes in `apps/training`.

## The main classes

| Class | What it does |
|---|---|
| `Config` (`util`) | the options and folders, as static values. `Config::readInput(argc, argv)` fills them |
| `TrainingOptions` (facetrain) | everything that can be chosen. `check()` refuses the values that cannot work |
| `ImageSource` (facetrain) | interface that gives the pixels of each image. `FolderImages` (`util`) reads them with ImageMagick |
| `TrainingListener` (facetrain) | is told what happens, and can stop the training. `ConsoleListener` (`util`) prints, writes the logs and saves the cascades |
| `Trainer` (facetrain) | `startTrainingCascade()` trains all the stages, and `keepTraining()` adds one feature |
| `TrainerSetManager` (facetrain) | interface that gives the training and validation images, and renews them after each stage |
| `TrainerSetCrop` (facetrain) | the one that is used: crops the scenes while it trains |
| `ClassificationTable` (facetrain) | the weights of the images, and the best threshold of each feature |
| `tuneStage` (facetrain) | how many votes a stage has to ask for, and its rates |
| `FacesFeatureFactory` (facetrain) | the list of features |
| `CascadeClassifier`, `Classifier`, `Hypothesy` (facedetect) | a cascade, one of its stages, and one of its features with threshold and weight |
| `IntegralImage` (facedetect) | the image, ready to compute features fast |
| `Detector` (facedetect) | goes through the windows of an image, and merges the boxes |

In the `trainer` program, this is what happens: `mainTrainer.cpp` reads the options, creates a `TrainerSetCrop` and gives
it to a `Trainer`. For each stage, the `Trainer` calls `keepTraining()` and `tuneStage()` until the stage is good enough,
tells the listener, which saves the cascade, and calls `resetSets()` to get harder scenes.

Errors are thrown as `std::runtime_error`, and each `main` prints them and returns 1.

## Find faces from your own C++ program

Use the C interface, `libs/facedetect/cpp/facedetect.h`. It needs no ImageMagick: you give it grey pixels, row by row.

```cpp title="find_faces.cpp"
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "facedetect.h"

//find_faces CASCADE PIXELS WIDTH HEIGHT
int main(int argc, char* argv[]){
	if(argc!=5) return 1;
	int width = atoi(argv[3]), height = atoi(argv[4]);

	std::vector<unsigned char> grey(width*height);
	FILE* f = fopen(argv[2],"rb");
	if(f==NULL || fread(grey.data(),1,grey.size(),f)!=grey.size()) return 1;
	fclose(f);

	char error[256];
	fd_detector* detector = fd_load(argv[1],error,sizeof(error));
	if(detector==NULL){
		fprintf(stderr,"%s\n",error);
		return 1;
	}

	fd_box* boxes;
	int n = fd_detect(detector,grey.data(),width,height,40,&boxes,error,sizeof(error));
	if(n<0){
		fprintf(stderr,"%s\n",error);
		return 1;
	}
	for(int i=0;i<n;i++) printf("x %d y %d side %d windows %d\n",boxes[i].x,boxes[i].y,boxes[i].w,boxes[i].windows);

	fd_free_boxes(boxes);
	fd_free(detector);
	return 0;
}
```

From the root of the repository:

```bash
make -C libs/facedetect
g++ -Ilibs/facedetect/cpp find_faces.cpp libs/facedetect/build/libfacedetect.a -o find_faces
convert dataset/samples/raw_validacao_analise/seinfeld.pgm -depth 8 gray:photo.gray
./find_faces libs/facedetect/facedetect/data/cascade_lfw_sun_24x24 photo.gray 588 285
```

```text
x 208 y 138 side 50 windows 38
x 86 y 98 side 50 windows 44
x 369 y 135 side 62 windows 31
x 294 y 188 side 50 windows 11
x 288 y 52 side 97 windows 1
x 195 y 198 side 62 windows 1
```

## Add a program

This one lists the stages of a cascade. Create the file:

```cpp title="viola/source/mainInspect.cpp"
#include <cstdio>
#include <stdexcept>

#include "classifier/headers/libclassifier.h"

//inspect CASCADE: how many features each stage has, and the share of votes it asks for
int main(int argc, char* argv[]){
    if(argc!=2){
        fprintf(stderr,"usage: %s cascade\n",argv[0]);
        return 1;
    }

    try{
        CascadeClassifier cascade;
        cascade.load(argv[1]);
        for(size_t i=0;i<cascade._classifiers.size();i++){
            const Classifier& stage = cascade._classifiers[i];
            printf("stage %d: %d features, accepts from %.3f\n",(int) i,(int) stage._hypothesis.size(),stage._ac);
        }
    }catch(const std::exception& e){
        fprintf(stderr,"%s\n",e.what());
        return 1;
    }
    return 0;
}
```

In the `makefile`, add its name to `BIN`, and a line with its `main`:

```makefile
BIN := $(addprefix build/bin/,detector trainer featureViewer evaluate inspect)

build/bin/inspect: build/viola/source/mainInspect.cpp.o
```

Then:

```bash
make -j8
build/bin/inspect ../../libs/facedetect/facedetect/data/cascade_lfw_sun_24x24
```

```text
stage 0: 4 features, accepts from 0.187
stage 1: 7 features, accepts from 0.228
stage 2: 5 features, accepts from 0.186
...
stage 24: 200 features, accepts from 0.443
```

New `.cpp` files in `util`, and in the folders of the libraries, are found by the makefiles without changes.

## The cascade file

A text file. The first line, `faces-rec-cascade-2`, is the version of the format, and then come the number of stages and
the stages. Files without that line, like those in `archive/classifiers`, are refused: they were trained before the
features were divided by the standard deviation, so their thresholds mean something else.

If you change how a feature is computed, change the version too, and train again.

## Tests

```bash
make -j8 test
```

| Test | What it checks |
|---|---|
| `test_classifier` | integral image, features, and saving and loading cascades |
| `test_detector` | how boxes are merged |
| `test_trainer` | AdaBoost, the rates of a stage, the crops, and that training and validation images are never mixed |
| `test_end_to_end` | trains a small cascade on drawn faces, then finds faces in new images |

The Python packages and the service have their own tests. See the README.

To run only one: `make run-test_trainer`. A new `tests/test_NAME.cpp` is found by the makefile. It returns
`report("name")`, from `check.h`, at the end of `main`.

To look for memory errors, build everything again with the sanitizers:

```bash
make clean
make -C ../../libs/facedetect clean
make -C ../../libs/facetrain clean
make -j8 test CXXFLAGS="-O1 -g -fsanitize=address,undefined"
```

Do the three `make clean` again before you go back to the normal build.

## This documentation

The site has three parts, which are published together:

| Part | Address | Files |
|---|---|---|
| main page | <https://danoan.github.io/faces-rec/> | `docs-home`, plain HTML |
| detection, this one | [`/detection/`](https://danoan.github.io/faces-rec/detection/) | `docs`, `mkdocs.yml` |
| recognition | [`/recognition/`](https://danoan.github.io/faces-rec/recognition/) | `docs-recognition`, `mkdocs-recognition.yml` |

From the root of the repository, to see one of them while you write:

```bash
pip install -r docs/requirements.txt
mkdocs serve          # http://127.0.0.1:8000/faces-rec/detection/. With -f mkdocs-recognition.yml, the other one
```

To make everything, in the folder `site`:

```bash
mkdocs build                               # stops if a link is broken
mkdocs build -f mkdocs-recognition.yml
cp -r docs-home/. site/
python3 -m http.server -d site             # http://127.0.0.1:8000
```

Each push to `master`, merged pull requests included, publishes the three. The job is
in `.github/workflows/docs.yml`, and its results are in the tab *Actions* on GitHub. If the build fails, the published site
stays as it was. The job doesn't compile the C++ code: after changing the lesson, run `make page` and commit the result.

## The lesson

[How does a computer find a face?](lesson/index.html) is a page for high-school students. It runs this same C++ code, compiled
to WebAssembly, so nothing is installed and the photos stay in the computer of the student. It also opens with a double click
on `docs/lesson/index.html`, without a server.

| File | What it has |
|---|---|
| `docs/lesson/index.html`, `style.css`, `app.js` | the texts, the drawings and the buttons. Edit them directly |
| `docs/lesson/lesson.js` | the C++ code and two cascades. Made by `make page` |
| `docs/lesson/code.js` | the pieces of C++ that the page shows, taken from the libraries. Made by `make page` |
| `apps/lesson/cpp/lesson.h` | what the page can ask the C++ code |
| `apps/lesson/cpp/drawings.cpp` | draws the faces and the other things. No photo of anybody is used |

```bash
cd apps/lesson
make -j2 test       # needs python3 with numpy, and node
make page           # after a change in the C++ code. Needs Emscripten
```

The tests compare the answers of `lesson.js` with the ones of the code compiled for your computer, and fail if `code.js` is
not up to date. To install [Emscripten](https://emscripten.org/docs/getting_started/downloads.html), follow its page, and
then `source emsdk_env.sh` in the terminal where you run `make page`.
