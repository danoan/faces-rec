# Developer guide

## The code

| File of `libs/facerec/facerec` | What it has |
|---|---|
| `prepare.py` | `prepare_face`: cuts a face and evens out the lighting |
| `eigenfaces.py` | the mathematics: `Eigenfaces`, and `choose_threshold` |
| `recognizer.py` | `FaceRecognizer`: compares, chooses the threshold, saves and loads |

| File of `apps/faces` | What it has |
|---|---|
| `faces/cli.py` | the options and what is printed |
| `faces/photos.py` | reads the photos, chooses the main face, goes through the folder of people, draws |
| `evaluate.py` | [measures](measuring.md) the whole program |

`facerec` only needs `numpy` and `pillow`. It doesn't find faces, read photos or print, and doesn't know `facedetect`. What joins
the two libraries goes in `apps/faces`.

## What happens in enroll

1. `photos.enroll` reads each photo in grey, and `facedetect.Detector` finds the faces.
2. `photos.main_face` chooses the main one, or skips the photo.
3. `facerec.prepare_face` cuts it.
4. `FaceRecognizer.fit` receives all the faces. First `_calibrate` hides some of them, several times, to choose the number of
   eigenfaces, the threshold and what to expect. Then the final model is made with all the photos.
5. `save` writes to another file first, and only then replaces the old model.

`identify` does the steps 1 and 3 with every face of the photo, and calls `FaceRecognizer.identify`.

## The HTTP service

`apps/server` is shared with the detection. The recognition is in `faces_server/recognizers.py`, which keeps each recognizer in a
folder, and in the calls of `app.py` that start with `/recognizers`. See the [HTTP API](http-api.md).

## The lesson

[The lesson](lesson/index.html) runs `libs/facerec` itself in the browser, with [Pyodide](https://pyodide.org), Python compiled to WebAssembly.
A change in the library is also a change in the lesson.

| | |
|---|---|
| `docs-recognition/lesson` | the page: text, drawings and buttons |
| `apps/lesson-recognition/lesson.py` | what the page asks. It has no mathematics of its own: it calls `facerec` |
| `apps/lesson-recognition/people.py` | draws the people, so that no photos of anybody are published |
| `apps/lesson-recognition/page_files.py` | called by MkDocs. Adds to the site the Python code, the detector of [the other lesson](https://danoan.github.io/faces-rec/detection/lesson/index.html), and Pyodide |

Pyodide, with NumPy and Pillow, is about 17 MB (10 MB to download, compressed). It isn't in the repository: it is downloaded from jsDelivr the first time that the
site is made, to `apps/lesson-recognition/build`, and only used if its SHA-256 is the expected one. The visitors get it from our own site.

```bash
make -C apps/lesson-recognition test       # needs numpy, pillow and node
```

The tests check what the text says about the drawings, and that the Python of the browser gives the same answers. If you change `people.py`, or how faces are
compared, and one of them fails, the text of the lesson may have to change too.

## Details that matter

- **Images are columns.** In every matrix, each column is an image and each row a pixel.
- **The small covariance matrix.** The one between pixels would be 1024 x 1024. The one between images is smaller if there are few,
  and gives the same eigenfaces.
- **The average that is subtracted** from a new face is the one of the database, never one of the new faces.
- **Distances grow with the number of eigenfaces**, so the threshold is only right for the number it was chosen with. That is why
  `_calibrate` uses the same number for the tests and for the final model.

## Tests

From the root of the repository, after `pip install .`:

```bash
python3 -m unittest discover -s libs/facerec/tests
python3 -m unittest discover -s apps/faces/tests
```

They test the package that is installed. To test the code of the repository while you change it, without installing again:

```bash
make -C libs/facedetect
export PYTHONPATH=$PWD/libs/facedetect:$PWD/libs/facerec:$PWD/apps/faces
```

The ones of the service also need `libs/facetrain` and `apps/server` in `PYTHONPATH`, the packages of `pip install '.[server]'`, and `httpx`:
`python3 -m unittest discover -s apps/server/tests`.

The tests of `facerec` draw their own faces. The ones of `apps/faces` use one photo, which is in `dataset/samples`.

## Change how faces are compared

1. [Measure](measuring.md) before, with two sets of photos if you can. What helps with one may be worse with the other.
2. Change `_Space` or `_distances`, in `recognizer.py`, or `prepare_face`.
3. Measure again, with the same options: the people and photos drawn are the same.
4. If the old models can't be used with the new code, change `_VERSION`. They will then give a clear error, instead of wrong
   names. This includes any change to `prepare_face`.

To try another method, make a class with the same `fit`, `identify`, `save` and `load`, and use it in `photos.enroll` and
`run_identify`.

## This documentation

The pages are the Markdown files in `docs-recognition`, and the settings are in `mkdocs-recognition.yml`. The one about detection is
apart, in `docs` and `mkdocs.yml`: each has its own menu and search. From the root of the repository:

```bash
pip install -r docs/requirements.txt
mkdocs serve -f mkdocs-recognition.yml       # http://127.0.0.1:8000/faces-rec/recognition/
```

The main page, with the links to the two, is `docs-home/index.html`. Each push to `master` publishes everything, with
`.github/workflows/docs.yml`.
