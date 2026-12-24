# Full example

From the photos to a new cascade, used by the `faces` command. This is how the cascade of the library was made.

## 1. Prepare the images

Follow [Preparing the images](images.md#with-lfw-and-sun2012), then build the programs:

```bash
cd apps/training
make -j8
```

## 2. Train

```bash
build/bin/trainer -c config/24x24/lfw_sun.conf -a 24 -b 24 -s 2 -w 4 -h 4 \
    -m 0.5 -t 0.995 -d 0.9 -f 1e-6 -n 25 -x 200 \
    -j 5000 -v 1300 -l 5000 -k 5000 -y 5000 -z 1 -F 6
```

It took 43 minutes on a computer with 8 cores and used about 1.2 GB for the table of features. The result had 25 stages
and 2,975 features, in `models/states/classifier_10000_24_2975`. On the validation images:

| | Wanted | Got |
|---|---|---|
| Scene windows taken for faces | 1 in a million (`-f`) | 5.5 in a million |
| Faces kept | 90% (`-d`) | 90% |

It stopped at the maximum of 25 stages, before it reached the false positive rate.

## 3. Measure it on whole photos

```bash
D=../../dataset/24x24/lfw_sun/test_images
C=../../models/states/classifier_10000_24_2975
build/bin/evaluate $C $D/labels_faces.txt
build/bin/evaluate $C $D/labels_non_faces.txt
```

| Test photos | Faces found | False positives per photo |
|---|---|---|
| 400 of people | 391 of 400 (97.8%) | 0.92 |
| 400 without people | | 0.75 |

Each takes some minutes. For the photos without people, ignore the line `DETECTION RATE: 0.0000 (0/0)`: there are no
faces to find.

??? question "Why 97.8% here, and 90% in the training?"
    The training asks about one crop of each face. In a photo, the detector tries many windows around the face, and
    only one of them has to pass.

    In the same way, a very small rate for each window still gives mistakes, because a photo has very many windows.

## 4. Use it in Python

```python
import numpy as np
from PIL import Image
import facedetect

grey = np.asarray(Image.open("photo.jpg").convert("L"))
detector = facedetect.Detector("models/states/classifier_10000_24_2975")
for box in detector.detect(grey, min_face=40):
    print(box.x, box.y, box.w, box.h, box.windows)
```

This needs the project installed (`pip install .`, in the root of the repository).

## 5. Make it the default

The `faces` command always uses the cascade of the library. To change it, replace that file and install again, from the
root of the repository:

```bash
cp models/states/classifier_10000_24_2975 libs/facedetect/facedetect/data/cascade_lfw_sun_24x24
pip install .
```

Then run the tests of `libs/facedetect` and `apps/faces`: some of them look for the faces of a real photo. People that
were enrolled with `faces enroll` should be enrolled again, because the new detector frames the faces in another way.

## If the result is not good

| Problem | Try |
|---|---|
| Too many false positives | more stages (`-n`), a lower `-f`, more photos without faces |
| Faces are missed | a higher `-d` and `-t`, more varied faces, or a smaller `-M` if they are small in the photo |
| The training is slow | a larger `-s`, fewer images (`-j`, `-l`, `-k`), more threads (`-F`) |
| `... do not fit in memory: training will be slow` | the table of features needs more than 5 GB (4 bytes x images x features): use a larger `-s` or fewer images |
