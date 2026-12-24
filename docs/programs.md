# The programs

They are in `apps/training/build/bin`, after [`make`](getting-started.md#build-and-test). The examples run in `apps/training`.

All four read the same [options](settings.md), and ignore the ones that are not for them. `-?` lists them all. This page
shows the ones that each program uses most.

## trainer

Trains a cascade, and saves it after each stage.

```bash
build/bin/trainer -c config/24x24/lfw_sun.conf -a 24 -b 24 -s 2 -w 4 -h 4 \
    -m 0.5 -t 0.995 -d 0.9 -f 1e-6 -n 25 -x 200 \
    -j 5000 -v 1300 -l 5000 -k 5000 -y 5000 -z 1 -F 6
```

| Option | Meaning | Default |
|---|---|---|
| `-c FILE` | [settings file](settings.md#settings-file), with the folders of the images | |
| `-a`, `-b` | width and height of the faces | 64, 64 |
| `-w`, `-h` | width and height of the smallest feature | 6, 6 |
| `-s` | pixels between a feature and the next, in size and in position. Smaller gives more features | 3 |
| `-m` | a stage is done when at most this share of the scenes passes | 0.7 |
| `-t` | share of the faces that each stage has to keep | 0.995 |
| `-d` | share of the faces that the whole cascade has to keep | 0.9 |
| `-f` | the training is done when at most this share of the scenes passes the whole cascade | 1e-14 |
| `-n` | maximum number of stages | 38 |
| `-x` | maximum number of features in a stage | 5000 |
| `-j`, `-v` | how many faces to use, in training and in validation | 300, 100 |
| `-l` | how many scene crops to train the first stage with | 10000 |
| `-k`, `-y` | how many scene crops to train the other stages, and to validate | 400, 200 |
| `-z` | seed of the random choices. Use one to be able to repeat a training. -1 uses the clock | -1 |
| `-F` | threads. They change the speed, not the result | 5 |

The first five stages may let 70% of the scenes pass, even if `-m` is lower, so that they stay small and fast.

**What it prints.** For each stage:

```text
TEMPO EXECUCAO (STAGE): 2.588 seg
STAGE 1: 5 features, FP 0.267150, DETECTION 0.9940 so far
/home/you/faces-rec/models/states/classifier_2000_1_8
```

`FP` is the share of the validation scenes that pass all the stages so far, and `DETECTION` the share of the validation
faces. In between, the `BEFORE DIFF` and `AFTER DIFF` lines show how many new scenes were found. `TOTAL READ` grows
faster and faster, because scenes that fool the cascade become rare.

**What it saves:**

- `models/states/classifier_IMAGES_STAGE_FEATURES`: the cascade up to that stage. `IMAGES` is how many images the stage
  was trained with, and `FEATURES` how many features the cascade has in all. Each file is a whole cascade, so the last
  one is the final result, and you can already try one while the training goes on. A new training can write over files
  with the same name: move the ones you want to keep.
- `log/trainer/log_TIME.txt`: the options that were used. `debug_TIME.txt`: every feature chosen, with its error.

**Why it stops early:**

| Message | What to do |
|---|---|
| `STOP: stage N cannot reject scenes while recognising ...` | the features cannot do better: lower `-t`, or use more features (smaller `-s`, larger `-x`) |
| `REACH END OF THE GROUP` | no scenes are left that fool the cascade: add more photos to `non_faces` |
| `STOP: no more images to train or to validate with` | the same, for training or validation |

A training cannot be continued: it always begins at the first stage.

## detector

Runs a cascade on one image, or on a folder of cropped faces.

```bash
mkdir -p ../../models
cp ../../libs/facedetect/facedetect/data/cascade_lfw_sun_24x24 ../../models/library
build/bin/detector -O library -Z /samples/raw_validacao_analise/seinfeld.pgm -M 40 -R
```

```text
TEMPO EXECUCAO (Detection Time): 0.726 seg
FACES: 6
x 208 y 138 w 50 h 50 score 0.2363 windows 38
x 86 y 98 w 50 h 50 score 0.2214 windows 44
x 369 y 135 w 62 h 62 score 0.1936 windows 31
x 294 y 188 w 50 h 50 score 0.1682 windows 11
x 288 y 52 w 97 h 97 score 0.1090 windows 1
x 195 y 198 w 62 h 62 score 0.0998 windows 1
```

`windows` is how many windows around that place were taken for a face. Real faces usually have many. Here the four faces
have 11 or more, and the two mistakes have 1. The `faces` command ignores boxes with fewer than 3.

| Option | Meaning | Default |
|---|---|---|
| `-O CASCADE` | look for faces in the image of `-Z`. The path is relative to `models` | |
| `-Z IMAGE` | the image. The path is relative to `dataset` and **has to begin with `/`** | |
| `-M` | smallest face to look for, in pixels. Larger is faster and makes fewer mistakes | the size of the training faces |
| `-R` | save the image with the boxes, in `output/detector/img_det.pgm`. Each run writes over it | |
| `-V` | open a window with the image | |
| `-N` | boxes that overlap more than this are merged, from 0 to 1 | 0.3 |
| `-P CASCADE -Q FOLDER` | instead of `-O` and `-Z`: ask whether each image of the folder is a face | |

With `-Q`, the images have to be crops like the ones used to train. `FOLDER` is relative to where you are:

```bash
build/bin/detector -P library -Q ../../dataset/24x24/lfw_sun/validation_images/faces
```

```text
FACES DETECTED 1230/1363
```

Without `-O` or `-Q` it does nothing, and gives no message.

## evaluate

Measures a cascade on [labelled images](images.md#labels-for-evaluate). Use it to compare two cascades.

```bash
build/bin/evaluate [options] CASCADE LABELS
```

Here both paths are normal ones, relative to where you are. The options come first, and are those of `detector`: `-M`
and `-N`. For example:

```bash
build/bin/evaluate ../../libs/facedetect/facedetect/data/cascade_lfw_sun_24x24 \
    ../../dataset/24x24/lfw_sun/test_images/labels_faces.txt
```

```text
faces/Aby_Har-Even_0001.pgm: 1/1 faces, 0 false positives
faces/Adel_Al-Jubeir_0001.pgm: 1/1 faces, 1 false positives
...
DETECTION RATE: 0.9775 (391/400)
FALSE POSITIVES PER IMAGE: 0.92
```

A face counts as found if a box overlaps its label by at least half (the area they share, over the area they cover
together). Every other box is a false positive, **even one that is on the face but is too small or too large**. So a
low rate can also mean that the labels frame the face in another way than the training crops do: look at the boxes with
`detector -R` before you conclude that the cascade is bad.

## featureViewer

Draws one feature over a face, to understand what the trainer chose.

```bash
mkdir -p ../../dataset/24x24/lfw_faces
cp ../../dataset/24x24/lfw_sun/training_images/faces/Abdel_Madi_Shabneh_0001.pgm ../../dataset/24x24/lfw_faces/
build/bin/featureViewer -a 24 -b 24 -s 3 -w 6 -h 6 -e 8808
```

The image is `output/features/8808.pgm`, of 24x24 pixels, so zoom in to see it.

- It always draws over that same photo, which is why it has to be copied first. Without it, the image is empty.
- `-e` is the number of the feature. `log/trainer/debug_TIME.txt` has the ones that were chosen: it is the last number of
  each `HYPOTHESY` line. Feature 8808 is the first one chosen in the [first training](getting-started.md#a-first-training).
- `-a`, `-b`, `-s`, `-w` and `-h` have to be those of the training, because the numbers depend on them.
- `FACES FACTORY 10469 10468` tells how many features there are, and the largest number `-e` can have. The program
  crashes with a larger one.
