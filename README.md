faces-rec
=========

Face detection (Viola-Jones, in C++) and face recognition (eigenfaces, in Python 3). Documentation: https://danoan.github.io/faces-rec/

    pip install .         # needs g++

    faces detect photo.jpg --draw marked.png
    faces enroll people/ --model my.npz
    faces identify photo.jpg --model my.npz

`people/` has one folder for each person, named after them, with photos where they are the only main face. `enroll` lists the
photos that it could not use, and says how well it expects to work with the others. Read that line, because it depends
on the photos. Measured with `apps/faces/evaluate.py`, with 5 photos of each person:

- AT&T (30 people, posed photos): 63% of the known faces named right, 4% wrong, the others "unknown". 90% of the strangers refused.
- LFW (20 people, press photos of any day): 11% named right, 5% wrong, the others "unknown". 92% of the strangers refused.

`detect` and `identify` print JSON with `--json`. `faces COMMAND --help` lists the options. The documentation of the recognition
is in https://danoan.github.io/faces-rec/recognition/.

    libs/facedetect     finds faces. C++, with a C interface (cpp/facedetect.h) and a Python package
    libs/facetrain      trains the detector. C++, with a C interface (cpp/facetrain.h) and a Python package
    libs/facerec        tells whose face it is. Python
    apps/faces          the program above, which only uses facedetect and facerec
    apps/training       the programs that train and measure the detector
    apps/server         a service to train, detect and recognise through HTTP
    apps/lesson         the code of docs/lesson, a page that teaches how the detection works, for high-school students
    apps/lesson-recognition   the code of docs-recognition/lesson, the same for the recognition
    experiments         recognition experiments with eigenfaces, apart from the program
    dataset/samples     the few images that the tests use. The datasets that are downloaded go to dataset too
    models              the cascades made by the training
    docs                documentation of the detection and its training
    docs-home           main page of the documentation
    docs-recognition    documentation of the recognition, a site apart
    archive             the original code and results of 2013 and 2014, not used any more

In Python:

    import facedetect, facerec
    boxes = facedetect.Detector().detect(grey, min_face=40)         # grey: 2-D numpy array of uint8
    match = facerec.FaceRecognizer.load("my.npz").identify(facerec.prepare_face(grey, boxes[0]))
    print(match.name, match.distance)                               # the name is None for a stranger

Or, from the photos to the names:

    import faces
    recognizer, counts, skipped = faces.enroll("people")            # one folder for each person
    for box, match in faces.identify(recognizer, "photo.jpg"): print(match.name, box)

To run the tests without installing (they need `numpy` and `pillow`):

    make -C libs/facetrain          # and facedetect, that it needs
    export PYTHONPATH=$PWD/libs/facedetect:$PWD/libs/facetrain:$PWD/libs/facerec:$PWD/apps/faces:$PWD/apps/server
    for d in libs/facedetect libs/facetrain libs/facerec apps/faces; do python3 -m unittest discover -s $d/tests; done
    python3 -m unittest discover -s apps/server/tests       # also needs fastapi, uvicorn, python-multipart and httpx
    make -C apps/lesson-recognition test                    # also needs node, and downloads Pyodide

Training the detector (apps/training)
=====================================

The documentation is in https://danoan.github.io/faces-rec/detection/: how to prepare the images, train and measure a detector, what
each program does, and how the code is organised. Its files are in `docs`, starting with [the overview](docs/index.md). To
see your changes as a site:

    pip install -r docs/requirements.txt
    mkdocs serve

Without the programs, in Python or through HTTP, with a page to try it in http://127.0.0.1:8000/docs:

    import facetrain
    facetrain.train("dataset/24x24/lfw_sun",stages=5,on_stage=print).save("my_cascade")

    pip install '.[server]'
    faces-server --dataset lfw=dataset/24x24/lfw_sun

With the programs, in short, with make, pkg-config and ImageMagick 6 (on Ubuntu, `libmagickwand-dev`):

    cd apps/training
    make -j8          # the programs trainer, detector, evaluate and featureViewer, in build/bin
    make -j8 test

Recognition experiments (experiments/eigenfaces)
================================================

    pip install -r experiments/eigenfaces/requirements.txt
    cd experiments
    python3 -m unittest eigenfaces.test.test_experiments
    python3 -m eigenfaces       # the experiments; 2 and 3 need the AT&T faces in dataset/att_faces
