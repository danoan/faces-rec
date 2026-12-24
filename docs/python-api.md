# Python API

`facetrain` trains a detector from Python. It needs no ImageMagick.

```bash
pip install .          # in the root of the repository. Needs g++
```

## Train

```python
import facetrain

data = facetrain.Dataset("dataset/24x24/lfw_sun")

def show(model):
    s = model.stages[-1]
    print("stage %d: %d features, %.2g false positives, %.1f%% of the faces" % (s.number, s.features, s.false_positives, 100*s.detection))

model = facetrain.train(data, stages=5, stage_features=50, step=3, smallest_feature=6,
                        faces=1000, validation_faces=500, scenes=1000, validation_scenes=1000,
                        seed=1, on_stage=show)
print(model.reason)
model.save("my_cascade")
```

This is a small training, of about 15 seconds on 8 cores. It prints something like this:

```text
stage 0: 3 features, 0.5 false positives, 99.6% of the faces
stage 1: 7 features, 0.26 false positives, 99.2% of the faces
stage 2: 7 features, 0.17 false positives, 98.8% of the faces
stage 3: 10 features, 0.12 false positives, 98.4% of the faces
stage 4: 11 features, 0.075 false positives, 98.0% of the faces
stages
```

`Dataset` reads the [folders](images.md#the-folders) of `prepare_dataset.py`. The size of the faces is the size of the images.

!!! note "Several processes"
    `if __name__ == "__main__":` is not needed: the training uses threads. But only one training can run at a time in a
    process, and a second one gets a `TrainingError`. To train several at the same time, use several processes.

## Options

They are the arguments of `train`. They mean the same as in the [`trainer`](programs.md#trainer) program:

| Argument | Meaning | Default | In `trainer` |
|---|---|---|---|
| `stages` | maximum number of stages | 25 | `-n` |
| `stage_features` | maximum number of features in a stage | 200 | `-x` |
| `false_positives` | the training is done when at most this share of the scenes passes the whole cascade | 1e-6 | `-f` |
| `detection` | share of the faces that the whole cascade has to keep | 0.9 | `-d` |
| `stage_false_positives` | a stage is done when at most this share of the scenes passes | 0.5 | `-m` |
| `stage_detection` | share of the faces that each stage has to keep | 0.995 | `-t` |
| `step` | pixels between a feature and the next | 2 | `-s` |
| `smallest_feature` | side of the smallest feature | 4 | `-w`, `-h` |
| `faces`, `validation_faces` | how many faces to use, at most. They are chosen by the seed | 5000, 1300 | `-j`, `-v` |
| `scenes`, `validation_scenes` | how many crops of the scenes | 5000, 5000 | `-k` and `-l`, `-y` |
| `seed` | the same seed, images and options give the same detector | 0 | `-z` |
| `threads` | 0 uses every processor. They change the speed, not the result | 0 | `-F` |

The defaults make a good detector, and take about an hour.

## The model

| | |
|---|---|
| `model.stages` | list of `Stage`: `number`, `features`, `total_features`, `images`, `false_positives`, `detection`, `seconds` |
| `model.reason` | why it ended: `reached` (the false positives you asked for), `stages` (the maximum), `no_improvement`, `no_images` (add more scenes) or `cancelled` |
| `model.save(path)` | writes the cascade, for `facedetect.Detector(path)`, `detector` and `evaluate` |
| `model.detector()` | a `facedetect.Detector`, ready to use |
| `model.cascade` | the content of the cascade file, in bytes |

```python
import numpy as np
from PIL import Image

grey = np.asarray(Image.open("photo.jpg").convert("L"))
for box in model.detector().detect(grey, min_face=40):
    print(box.x, box.y, box.w, box.h, box.windows)
```

## Follow and stop a training

| Argument | Called |
|---|---|
| `on_stage(model)` | after each stage, with the model so far. You can already save it or use it |
| `on_feature(stage, features, false_positives, detection)` | after each feature. The rates are those of the stage alone |
| `on_search(kind, have, wanted)` | when it starts to look for harder scenes |
| `cancelled()` | often. When it returns `True`, the training ends and the stages already done are kept |

```python
import time
end = time.time() + 600
model = facetrain.train(data, cancelled=lambda: time.time() > end)      # at most about 10 minutes
```

An exception in one of these functions, or Ctrl+C, stops the training and is raised by `train`. Save in `on_stage` if you
do not want to lose what was done.

## Make a dataset from your photos

```python
report = facetrain.build_dataset("my_photos/faces", "my_photos/scenes", "dataset/mine")
print(report["images"])
print(report["skipped"])        # files that could not be used, with the reason
```

- `faces`: photos already framed on one face. Put the photos of the same person in a subfolder, so that they are never
  used both to train and to validate.
- `scenes`: photos **without any face**.

It crops the faces to a square, resizes them to 24x24, and keeps 20% of the people and of the scenes to validate with.

## Errors

`DatasetError` when images are missing or cannot be read, and `TrainingError` when the options cannot work.
