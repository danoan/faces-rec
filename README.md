faces-rec
=========

Face detection (Viola-Jones, in C++) and face recognition (eigenfaces, in Python 3).

    pip install .         # needs g++

    faces detect photo.jpg --draw marked.png
    faces enroll people/ --model my.npz
    faces identify photo.jpg --model my.npz

`people/` has one folder for each person, named after them, with photos where they are the only main face. `enroll` lists the
photos that it could not use, and says how well it expects to work with the others. Read that line, because it depends
on the photos. Measured with `apps/faces/evaluate.py`, with 5 photos of each person:

- AT&T (30 people, posed photos): 63% of the known faces named right, 4% wrong, the others "unknown". 90% of the strangers refused.
- LFW (20 people, press photos of any day): 11% named right, 5% wrong, the others "unknown". 92% of the strangers refused.

`detect` and `identify` print JSON with `--json`. `faces COMMAND --help` lists the options.

    libs/facedetect     finds faces. C++, with a C interface (cpp/facedetect.h) and a Python package
    libs/facerec        tells whose face it is. Python
    apps/faces          the program above, which only uses the two libraries
    apps/training       the programs that train and measure the detector
    experiments         recognition experiments with eigenfaces, apart from the program
    dataset/samples     the few images that the tests use. The datasets that are downloaded go to dataset too
    models              the cascades made by the training
    archive             the original code and results of 2013 and 2014, not used any more

In Python:

    import facedetect, facerec
    boxes = facedetect.Detector().detect(grey, min_face=40)         # grey: 2-D numpy array of uint8
    match = facerec.FaceRecognizer.load("my.npz").identify(facerec.prepare_face(grey, boxes[0]))
    print(match.name, match.distance)                               # the name is None for a stranger

To run the tests without installing (they need `numpy` and `pillow`):

    make -C libs/facedetect
    export PYTHONPATH=libs/facedetect:libs/facerec:apps/faces
    for d in libs/facedetect libs/facerec apps/faces; do python3 -m unittest discover -s $d/tests; done

Training the detector (apps/training)
=====================================

The detector itself is the library in `libs/facedetect`. The programs that train and measure it also need make,
pkg-config and ImageMagick 6 (on Ubuntu, `libmagickwand-dev`).

    cd apps/training
    make -j8          # programs in build/bin
    make -j8 test     # tests, on drawn faces

To train it you need photos of faces and photos **without any face**. From LFW (`lfw.tgz`, unpacked in `dataset/lfw`)
and SUN2012 (`SUN2012pascalformat.tar.gz`, kept in `dataset/downloads`), `prepare_dataset.py` builds the training,
validation and test folders, with no person or photo in more than one of them (it needs `pillow`):

    python3 apps/training/prepare_dataset.py faces  dataset/lfw dataset/24x24/lfw_sun
    python3 apps/training/prepare_dataset.py scenes dataset/downloads/SUN2012pascalformat.tar.gz dataset/24x24/lfw_sun

`config/24x24/lfw_sun.conf` reads those folders. The other files in `config` have the folders of other
computers: change their `PROJECT_PATH`, or delete that line to use this folder.

    cd apps/training
    build/bin/trainer.out -c config/24x24/lfw_sun.conf -a 24 -b 24 -s 2 -w 4 -h 4 -m 0.5 -t 0.995 -d 0.9 -f 1e-6 \
        -n 25 -x 200 -j 5000 -v 1300 -l 5000 -k 5000 -y 5000 -z 1 -F 6

The cascade is saved after each stage in `models/states`. The rates that are printed are measured on
the validation images. To use a cascade (`-O` is relative to `models`, `-Z` to `dataset`):

    build/bin/detector.out -O states/NAME -Z /samples/raw_validacao_analise/seinfeld.pgm -M 40 -R
    build/bin/evaluate.out ../../models/states/NAME ../../dataset/samples/raw_validacao_analise/labels.txt

`-M` is the smallest face in pixels, `-R` saves the image with the faces in `output/detector`, `-V` opens
it in a window. `-?` lists every option.

The cascade that the library uses is `libs/facedetect/facedetect/data/cascade_lfw_sun_24x24`.

The cascades that are in `archive/classifiers` are from before the features were normalised, and cannot be loaded any
more. The CUDA trainer, in `archive/src_c`, still computes the old features and is not built.

Recognition experiments (experiments/eigenfaces)
================================================

    pip install -r experiments/eigenfaces/requirements.txt
    cd experiments
    python3 -m unittest eigenfaces.test.test_experiments
    python3 -m eigenfaces       # the experiments; 2 and 3 need the AT&T faces in dataset/att_faces
