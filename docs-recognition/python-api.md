# Python API

Three packages, installed by `pip install .`: `facedetect` finds the faces, `facerec` tells whose they are, and `faces` joins the two.

## From photos to names

`faces` does the same as the [command](command.md):

```python
import faces

recognizer, counts, skipped = faces.enroll("people")      # one folder for each person
recognizer.save("my.npz")

for box, match in faces.identify(recognizer, "photo.jpg"):
    print(match.name or "unknown", box.x, box.y, "distance %.2f" % match.distance)
```

| Function | What it does |
|---|---|
| `enroll(people, min_face=None, min_windows=3)` | learns. `people` is a [folder](photos.md#the-folders), or a dictionary with the photos of each person: `{"Ana": ["1.jpg", "2.jpg"], ...}`. Returns the [recognizer](#facerecognizern_eigenfaces80), how many photos of each person were used, and the list of (photo, why it was skipped) |
| `identify(recognizer, photo, min_face=None, min_windows=3)` | returns (`Box`, `Match`) for each face. `photo` is a path, or a 2-D array of `uint8` |

Both raise `faces.PhotoError` when the photos can't be used. `min_face` is 5% of the shorter side of the photo unless you give it.

## With the two libraries

To choose each step yourself. This finds, prepares and compares the [AT&T faces](getting-started.md#get-some-faces):

```python title="example.py"
import os

import facedetect
import facerec
import numpy as np
from PIL import Image

detector = facedetect.Detector()

def read_face(path):
    """The main face of a photo, ready to compare. None if there is none"""
    grey = np.array(Image.open(path).convert("L"))
    boxes = [b for b in detector.detect(grey) if b.windows >= 3]
    if not boxes:
        return None
    return facerec.prepare_face(grey, max(boxes, key=lambda b: b.windows * b.w))

faces, names = [], []
for person in sorted(os.listdir("people")):
    for photo in sorted(os.listdir(os.path.join("people", person))):
        face = read_face(os.path.join("people", person, photo))
        if face is not None:
            faces.append(face)
            names.append(person)

recognizer = facerec.FaceRecognizer().fit(faces, names)
print(len(faces), "faces, threshold %.3f" % recognizer.threshold)
recognizer.save("my.npz")

recognizer = facerec.FaceRecognizer.load("my.npz")
for photo in ("s2/9.pgm", "s4/10.pgm"):
    print(photo, recognizer.identify(read_face("dataset/att_faces/" + photo)))
```

```text
50 faces, threshold 0.843
s2/9.pgm Match(name='s2', distance=0.5601312869671101, closest='s2')
s4/10.pgm Match(name=None, distance=1.046139881225661, closest='s3')
```

## facerec

### prepare_face(grey, box, size=32)

Cuts a face from a photo, makes it `size` x `size`, and evens out the lighting. `grey` is a 2-D array of `uint8`. `box` is
anything that starts with x, y, width and height, such as a `Box` of `facedetect`. Raises `ValueError` if the box is outside
of the photo.

Use it for the faces of the database **and** for the ones to identify. Faces prepared in another way cannot be compared.

### FaceRecognizer(n_eigenfaces=80)

`n_eigenfaces` is how many eigenfaces to use, at most. With few photos it uses fewer: about three quarters of the photos that
are left when some are hidden to [choose the threshold](index.md#how-the-threshold-is-chosen).

| Method | What it does |
|---|---|
| `fit(faces, names)` | learns. `faces` are images of the same size, and `names` tells whose each one is. Returns the recognizer |
| `identify(face)` | returns a `Match` |
| `save(path)` | writes a [model file](model.md) |
| `FaceRecognizer.load(path)` | reads it |

| Attribute, after `fit` or `load` | Meaning |
|---|---|
| `threshold` | distance above which a face is of somebody unknown |
| `expected_known` | share of the faces of known people that should be named right, from 0 to 1. `None` if it could not be tested |
| `expected_unknown` | share of the strangers that should be refused. `None` too |
| `names` | whose each enrolled face is |

### Look inside

After `fit` or `load`, to see what it learned. [The lesson](lesson/index.html) is made with these:

| | |
|---|---|
| `average_face` | the average of the enrolled faces, an image with numbers from 0 to 255 |
| `eigenfaces` | the ones that are used, the most important first: an array of images. They have positive and negative numbers |
| `eigenvalues` | how much the faces differ along each eigenface |
| `describe(face)` | the numbers that are compared, one for each eigenface. The distance between two faces is the one between their descriptions |
| `rebuild(face, n=None)` | the face made again with only the `n` first eigenfaces, or with all that are used |
| `ranking(face)` | list of (name, distance) of everybody, the most similar first |

```python
import numpy as np
from PIL import Image

face = recognizer.eigenfaces[0]
Image.fromarray(np.uint8(127.5 + 127.5 * face / abs(face).max())).resize((256, 256)).save("eigenface.png")
```

### Match

| Field | Meaning |
|---|---|
| `name` | the person, or `None` if unknown |
| `distance` | to the closest enrolled face, from 0 to 2 |
| `closest` | whose that face is, even if `name` is `None` |

### Errors

| Error | When |
|---|---|
| `ValueError` | the faces cannot be used: fewer than two people, too few photos, different sizes, or `identify` before `fit` |
| `ModelError` | the file is not a model, is damaged, or is of another version |
| `OSError` | the file cannot be opened or written |

### Eigenfaces(X, n=0)

The method alone, without names or threshold, to experiment. Each **column** of `X` is an image. It has `mean`, `faces` (one
eigenface in each column) and `eigenvalues`, and `project(Y)` describes the images of `Y` with the eigenfaces. If `n` is 0,
it keeps all of them.

## Change the threshold

The one that is chosen gives the same importance to naming the known people and to refusing strangers. If one of them matters
more to you, change it. It is saved with the model:

```python
import facerec

recognizer = facerec.FaceRecognizer.load("my.npz")
recognizer.threshold = 0.7       # more demanding: fewer wrong names, more "unknown"
recognizer.save("strict.npz")
```

This is what it changes with the model of the example, tried on the other 5 photos of the 10 people, and on 60 photos of
the 30 strangers (a face was found in 58):

| Threshold | Named right | Given a wrong name | Strangers refused |
|---|---|---|---|
| 0.6 | 20% | 0% | 97% |
| 0.7 | 28% | 0% | 91% |
| 0.843, the one chosen | 54% | 4% | 81% |
| 1.0 | 80% | 12% | 47% |
| 1.1 | 80% | 20% | 5% |

## facedetect

`Detector(cascade=...)` loads a cascade. Without arguments, it uses the one that comes with the package.
`detect(grey, min_face=0)` returns a list of `Box`, the best first:

| Field of `Box` | Meaning |
|---|---|
| `x`, `y`, `w`, `h` | where the face is, in pixels |
| `score` | by how much the votes exceeded what was needed |
| `windows` | in how many windows around it the face was also found. The `faces` command ignores less than 3 |

To use a detector that you trained: `facedetect.Detector("my_cascade")`. The `faces` command always uses the one of the package.
