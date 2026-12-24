# Getting started

## Install what it needs

On Ubuntu:

```bash
sudo apt install g++ make pkg-config libmagickwand-dev
```

ImageMagick has to be version 6. To prepare images you also need Python 3 with `pillow`. No graphics card is used.

## Build and test

```bash
cd apps/training
make -j8          # the programs, in build/bin
make -j8 test     # the tests. They draw their own images
```

`make` also builds the `libs/facedetect` library. `make clean` deletes the `build` folder.

!!! warning "Keep the repository where you built it"
    The programs remember the folder of the repository from when they were compiled. If you move it, run
    `make clean` and `make` again.

## Try the detector

These commands run in `apps/training`, and need no download. They measure the cascade that comes with the library, on
a photo with four faces:

```bash
build/bin/evaluate -M 24 ../../libs/facedetect/facedetect/data/cascade_lfw_sun_24x24 \
    ../../dataset/samples/raw_validacao_analise/labels.txt
```

```text
seinfeld.pgm: 3/4 faces, 3 false positives
DETECTION RATE: 0.7500 (3/4)
FALSE POSITIVES PER IMAGE: 3.00
```

## A first training

This needs the [training images](images.md) in `dataset/24x24/lfw_sun`. With few images and features, it takes about half
a minute on a computer with 8 cores. The result is a cascade to try things with, not a good detector.

```bash
build/bin/trainer -c config/24x24/lfw_sun.conf -a 24 -b 24 -s 3 -w 6 -h 6 \
    -m 0.5 -t 0.995 -d 0.9 -f 1e-6 -n 5 -x 50 \
    -j 1000 -v 500 -l 1000 -k 1000 -y 1000 -z 1 -F 4
```

The last lines are like these. The exact numbers can change from one computer to another:

```text
STAGE 4: 6 features, FP 0.067187, DETECTION 0.9820 so far
/home/you/faces-rec/models/states/classifier_2000_4_57
CASCADE: 5 stages, 57 features. On the validation set: FP 0.0671868 (wanted 1e-06), DETECTION 0.9820 (wanted 0.9000)
```

See what it finds, using the name that the trainer printed:

```bash
build/bin/detector -O states/classifier_2000_4_57 -Z /samples/raw_validacao_analise/seinfeld.pgm -M 40 -R
```

It finds 51 "faces" in the photo with four, because it still accepts about 7% of the windows without a face. The cascade
of the library accepts around 5 in a million. The [full example](full-example.md) shows how to get there.
