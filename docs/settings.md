# Settings

## Settings file

`-c FILE` tells the programs where the folders are. `config/24x24/lfw_sun.conf`:

```text
LOG_PATH= /log
CLASSIFIERS_PATH= /models
STATES_PATH= /states
DATASET_PATH=  /dataset
ATT_FACES_PATH= /att_faces

TRAINING_IMG_PATH= /24x24/lfw_sun/training_images
VALIDATION_IMG_PATH= /24x24/lfw_sun/validation_images
TEST_IMG_PATH= /24x24/lfw_sun/test_images

TEST_FACES_PATH= /faces
TRAINING_FACES_PATH= /faces
TRAINING_SCENES_PATH= /non_faces

VALIDATION_FACES_PATH= /faces
VALIDATION_SCENES_PATH= /non_faces
```

!!! warning "The order matters, not the names"
    The lines are read by position. Keep all of them, in this order, with a space after each `=` and no spaces in the
    paths. Comments are not allowed.

Each path is added to another one:

| Line | Is inside |
|---|---|
| `LOG_PATH`, `CLASSIFIERS_PATH`, `DATASET_PATH` | the repository |
| `STATES_PATH` | `CLASSIFIERS_PATH` |
| `TRAINING_IMG_PATH`, `VALIDATION_IMG_PATH` | `DATASET_PATH` |
| `TRAINING_FACES_PATH`, `TRAINING_SCENES_PATH` | `TRAINING_IMG_PATH` |
| `VALIDATION_FACES_PATH`, `VALIDATION_SCENES_PATH` | `VALIDATION_IMG_PATH` |
| `ATT_FACES_PATH`, `TEST_IMG_PATH`, `TEST_FACES_PATH` | not used by any program, but the lines have to be there |

A first line `PROJECT_PATH= /some/folder` is optional, and replaces the folder of the repository.

To use your own images, copy `lfw_sun.conf` and change `TRAINING_IMG_PATH` and `VALIDATION_IMG_PATH`. The other files in
`config` are from the original work, and point to folders of other computers.

`detector` needs `-c` only if your models or images are in other folders.

## All the options

The defaults are for 64x64 faces and a very small training, so give the trainer all the options of the
[example](programs.md#trainer).

| Option | Program | Meaning |
|---|---|---|
| `-c` | all | settings file |
| `-a` `-b` | trainer, featureViewer | size of the faces. `detector` and `evaluate` read it from the cascade |
| `-s` `-w` `-h` | trainer, featureViewer | which features exist |
| `-m` `-t` `-d` `-f` `-n` `-x` | trainer | when a stage, and the training, are done |
| `-j` `-k` `-l` `-v` `-y` | trainer | how many images |
| `-z` | trainer | random seed |
| `-F` | trainer | threads |
| `-u` | trainer | remember the features of the training faces. Not needed: the trainer already sorts them once for each stage |
| `-i` | trainer | how many faces `-u` can remember, more or less |
| `-O` `-P` `-Q` `-Z` | detector | what to look at, and with which cascade |
| `-R` `-V` | detector | save or show the boxes |
| `-M` | detector, evaluate | smallest face, in pixels |
| `-C` | detector, evaluate | the same, as a multiple of the size of the training faces. It replaces `-M` |
| `-G` | detector, evaluate | how many window sizes to try, each 25% larger than the one before. 0, the default, tries all |
| `-S` | detector, evaluate | pixels between a window and the next, for the smallest window. It grows with the window. Default: 1 |
| `-N` | detector, evaluate | overlap above which boxes are merged |
| `-e` | featureViewer | number of the feature |

## Options that do nothing

They are still accepted, or listed by `-?`, but have no effect:

| Option | Why |
|---|---|
| `-r` | the sizes of the features grow by `-s` pixels, and no longer by a factor |
| `-W` `-H` | replaced by `-M` |
| `-A` `-B` `-D` `-E` | were for the CUDA trainer |
| `-g` | CUDA. The program stops with a message |
| `-p` `-q` | turn on two log files where nothing is written |
