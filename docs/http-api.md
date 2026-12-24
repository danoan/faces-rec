# HTTP API

`faces-server` lets any program train a detector and use it. The interface is described with OpenAPI, so there is a page to
try each call, and tools can generate clients for other languages.

## Start it

```bash
pip install '.[server]'         # in the root of the repository. Needs g++
faces-server --dataset lfw=dataset/24x24/lfw_sun
```

Open <http://127.0.0.1:8000/docs>, choose a call and press *Try it out*. The page takes Swagger from the internet, but the
API does not need it.

| Option | Meaning |
|---|---|
| `--dataset NAME=FOLDER` | offer a [dataset](images.md#the-folders) that is already on this computer. It can be repeated |
| `--folder` | where models and the images that are sent are kept. This folder, by default |
| `--port` | 8000, by default |
| `--threads` | threads of each training. By default, one for each processor |

!!! warning "Only for this computer"
    There are no users or passwords, so the service only listens to the computer where it runs, and refuses requests that
    pages of other sites try to make. Do not put it behind a proxy that others can reach.

## The calls

| Call | What it does |
|---|---|
| `GET /datasets` | list the datasets |
| `POST /datasets` | send images, in a zip |
| `POST /trainings` | start a training. It answers right away, with the `id` |
| `GET /trainings` | list the trainings |
| `GET /trainings/{id}` | see how a training is going |
| `GET /trainings/{id}/events` | follow it, as it happens |
| `POST /trainings/{id}/cancel` | stop it, and keep the stages already done |
| `GET /models` | list the detectors. `default` is the one of the library |
| `GET /models/{id}/file` | download the cascade |
| `POST /models/{id}/detect` | find the faces of a photo |

## Example

Start a small training. The options are those of the [Python API](python-api.md#options), without `threads`:

```bash
curl -X POST http://127.0.0.1:8000/trainings -H 'Content-Type: application/json' -d '{
  "dataset": "lfw",
  "options": {"stages": 5, "stage_features": 50, "step": 3, "smallest_feature": 6,
              "faces": 1000, "validation_faces": 500, "scenes": 1000, "validation_scenes": 1000}
}'
```

The answer has the `id`, that is also the one of the model. Follow it until it ends:

```bash
curl -N http://127.0.0.1:8000/trainings/ID/events
```

```text
event: stage
data: {"number": 0, "features": 3, "total_features": 3, "images": 2000, "false_positives": 0.498, "detection": 0.996, "seconds": 3.5}

event: progress
data: {"doing": "looking for validation scenes that fool the detector", "stage": 1, "have": 498, "wanted": 1000}

event: progress
data: {"doing": "adding features", "stage": 1, "features": 1, "false_positives": 1.0, "detection": 1.0}

event: stage
data: {"number": 1, "features": 7, "total_features": 10, "images": 2000, "false_positives": 0.263, "detection": 0.992, "seconds": 1.8}

...

event: end
data: {"id": "20261224-124036-018eda", "state": "done", "reason": "stages", ...}
```

Then find the faces of a photo, already possible after the first stage:

```bash
curl -F photo=@photo.jpg 'http://127.0.0.1:8000/models/ID/detect?min_face=40'
```

```text
{"width": 588, "height": 285, "faces": [
  {"x": 208, "y": 138, "w": 50, "h": 50, "score": 0.236, "windows": 38},
  {"x": 86, "y": 98, "w": 50, "h": 50, "score": 0.221, "windows": 44},
  {"x": 369, "y": 135, "w": 62, "h": 62, "score": 0.194, "windows": 31},
  {"x": 294, "y": 188, "w": 50, "h": 50, "score": 0.168, "windows": 11}
]}
```

`min_face` is 5% of the shorter side of the photo unless you give it, and `min_windows` is 3: faces found in fewer windows
are left out.

## Send your own images

A zip with two folders, `faces` and `scenes`. They are the same as in
[`build_dataset`](python-api.md#make-a-dataset-from-your-photos):

```text
faces/ana/1.jpg
faces/ana/2.jpg
faces/bruno/1.jpg
scenes/street.jpg
scenes/kitchen.jpg
```

```bash
curl -F name=mine -F images=@photos.zip http://127.0.0.1:8000/datasets
```

The answer tells how many images there are, and which were skipped and why. A zip can have up to 2 GB.

## How a training goes

| `state` | |
|---|---|
| `queued` | waiting. Only one training runs at a time |
| `running` | `stages` has what was done, and `progress` what it is doing now |
| `done` | `reason` tells why it ended, as in [Python](python-api.md#the-model) |
| `cancelled` | the stages already done make a detector |
| `failed` | `error` has the reason |
| `interrupted` | the service was stopped. The stages already done make a detector, but the training cannot go on |

## Recognise people

The same service tells whose face it is, with the calls that start with `/recognizers`. They are in the
[documentation of the recognition](https://danoan.github.io/faces-rec/recognition/http-api/).

## For developers

The service is in `apps/server/faces_server`:

| File | What it has |
|---|---|
| `app.py` | the calls, and what they accept and answer. The OpenAPI description comes from here |
| `store.py` | the files: `models/ID/training.json`, `models/ID/cascade` and `dataset/uploads/NAME` |
| `runner.py` | the queue. Starts a process for each training, and stops it |
| `worker.py` | that process. It calls `facetrain.train` and writes `training.json` |
| `recognizers.py` | the recognition: `models/recognizers/NAME` |
