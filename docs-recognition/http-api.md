# HTTP API

`faces-server` lets any program learn people and recognise them. It is the same service that
[trains detectors](https://danoan.github.io/faces-rec/detection/http-api/). It is described with OpenAPI, so there is a page to try each call, and tools
can generate clients for other languages.

## Start it

```bash
pip install '.[server]'         # in the root of the repository. Needs g++
faces-server
```

Open <http://127.0.0.1:8000/docs>, choose a call and press *Try it out*. The page takes Swagger from the internet, but the API does not
need it. `--port` changes the port, and `--folder` where things are kept.

!!! warning "Only for this computer"
    There are no users or passwords, so the service only listens to the computer where it runs, and refuses requests that pages of other
    sites try to make. Do not put it behind a proxy that others can reach.

## The calls

| Call | What it does |
|---|---|
| `POST /recognizers` | learn some people, from a zip with their photos |
| `GET /recognizers` | list the recognizers |
| `GET /recognizers/{name}` | see who it knows, and how well it should work |
| `POST /recognizers/{name}/identify` | tell who is in a photo |
| `GET /recognizers/{name}/average` | see the average face, a PNG |
| `GET /recognizers/{name}/eigenfaces/{number}` | see an eigenface, a PNG. 1 is the most important |
| `GET /recognizers/{name}/file` | download the [model file](model.md), for Python or for the `faces` command |
| `DELETE /recognizers/{name}` | delete it |

## Learn

Make a zip with one folder for each person, as for [`faces enroll`](photos.md#the-folders). With the
[AT&T faces](getting-started.md#get-some-faces) in `people`:

```bash
(cd people && zip -qr ../people.zip .)
curl -F name=friends -F people=@people.zip http://127.0.0.1:8000/recognizers
```

```text
{"name": "friends", "created": "2026-12-24T15:27:48+00:00",
 "people": {"s1": 5, "s10": 5, "s2": 5, "s3": 5, "s4": 5, "s5": 5, "s6": 5, "s7": 5, "s8": 5, "s9": 5},
 "eigenfaces": 24, "threshold": 0.843, "expected_known": 0.65, "expected_unknown": 0.88, "skipped": []}
```

It answers when everything is done: each photo takes about a tenth of a second. `skipped` tells which photos could not be used, and why.
`expected_known` and `expected_unknown` are [an estimate](index.md#how-the-threshold-is-chosen), and are `null` when there are too few photos to know.

The folder where a photo is gives the name of the person. A zip can have up to 2000 photos and 1 GB. To change a recognizer, delete it and send all the photos again.

## Identify

```bash
curl -F photo=@photo.jpg 'http://127.0.0.1:8000/recognizers/friends/identify?similar=2'
```

```text
{"width": 92, "height": 112, "threshold": 0.843, "faces": [
  {"x": 12, "y": 27, "w": 73, "h": 73, "score": 0.127, "windows": 15,
   "name": "s2", "distance": 0.561, "closest": "s2",
   "ranking": [{"name": "s2", "distance": 0.561}, {"name": "s8", "distance": 1.111}]}
]}
```

`name` is `null` for somebody unknown. `ranking` has the most similar people, even then.

| Parameter | Meaning | Default |
|---|---|---|
| `threshold` | another [threshold](python-api.md#change-the-threshold), only for this call | the one that was chosen |
| `similar` | how many people `ranking` has, at most | 3 |
| `min_face` | side of the smallest face, in pixels | 5% of the shorter side of the photo |
| `min_windows` | leave out the faces found in fewer windows | 3 |

## When something is wrong

The answer has the reason, in `detail`:

| Code | When |
|---|---|
| 404 | there is no recognizer with this name, or it has fewer eigenfaces |
| 409 | there is already a recognizer with this name, or its file is damaged |
| 413 | the zip or the photo is too large |
| 422 | the photos can't be used, or a parameter is wrong |

## What is kept

Only `models/recognizers/NAME`, in the folder of the service: the model, and who is in it. The photos are not kept. But the model has the
names, and something close to the faces, so it is personal data too. Delete it when you no longer need it.
