# Overview

The training app, in `apps/training`, makes and measures the **cascade**: the file that tells the face detector what a
face looks like. You need it to train a detector with your own images, or to change how the training works. To only find
or recognise faces, use the `faces` command or the `libs/facedetect` library, which already come with a cascade. They have
[their own documentation](https://danoan.github.io/faces-rec/recognition/).

There are three ways to train. All use the same code, and give the same cascade for the same images and options:

- the [programs](programs.md), from the terminal
- the [Python API](python-api.md)
- the [HTTP API](http-api.md), that you can try from the browser

## What is where

| Part | What it does |
|---|---|
| `libs/facedetect` | The library. Loads a cascade and finds the faces of an image. It has a C++, a C and a Python interface |
| `libs/facetrain` | The training itself: features, AdaBoost and the search for harder images. It has a C++, a C and a [Python](python-api.md) interface |
| `apps/training` | The programs of this page. They use the two libraries, and add reading images, measuring and drawing |
| `apps/server` | A service to train and detect [through HTTP](http-api.md) |
| `apps/faces` | The `faces` command. It does not train |

The training app builds four programs, in `apps/training/build/bin`:

| Program | Use it to |
|---|---|
| [`trainer`](programs.md#trainer) | train a cascade |
| [`detector`](programs.md#detector) | see what a cascade finds in one image |
| [`evaluate`](programs.md#evaluate) | measure a cascade on many labelled images |
| [`featureViewer`](programs.md#featureviewer) | draw one of the features the trainer can choose |

A script, [`prepare_dataset.py`](images.md), builds the folders of images they need.

## How the detector works

The detector looks at an image through square windows of every size and position, and asks the cascade whether each one
is a face. It is the method of Viola and Jones.

- A **feature** compares the mean brightness of black and white rectangles in the window:
  `(mean of black - mean of white) / standard deviation of the window`. There are five shapes, in many sizes and positions.
- A **stage** is a group of features that vote. The window passes if enough of the votes, weighted, say "face".
- A **cascade** is a list of stages. A window has to pass all of them. Most windows are refused by the first ones, which
  have few features, and that makes it fast.

Windows that overlap are then merged, so that each face gives one box.

## How the training works

The trainer builds one stage at a time:

1. **Choose features.** AdaBoost adds the feature that best separates faces from scenes, then gives more weight to the
   images it got wrong, and repeats.
2. **Tune the stage.** After each feature, the stage is set to keep the share of the *validation* faces that you asked
   for (`-t`), and the share of validation scenes that still pass is measured.
3. **Finish the stage** when few enough scenes pass (`-m`), or when it has the maximum number of features (`-x`).
4. **Save** the cascade made so far.
5. **Find harder scenes.** Scenes that the cascade already refuses are replaced by new ones that fool it.

It stops when the cascade reaches the false positive rate you asked for (`-f`), has the maximum number of stages (`-n`),
or cannot improve.

!!! note "Training and validation images are different"
    Features are chosen with the training images. The rates that are printed come from the validation images. Neither
    says how the detector does on whole photos: for that, use `evaluate` with the test images.
