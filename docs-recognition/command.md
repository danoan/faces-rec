# The faces command

| Command | Use it to |
|---|---|
| [`faces enroll`](#enroll) | learn the faces of some people |
| [`faces identify`](#identify) | tell who is in a photo |
| [`faces detect`](#detect) | only find the faces of a photo |

`faces COMMAND --help` lists the options. `python3 -m faces` does the same as `faces`.

## enroll

```bash
faces enroll PEOPLE --model FILE
```

Reads the [folder of people](photos.md#the-folders), finds the face of each photo, and saves a [model](model.md) in `FILE`.
It prints the photos that were skipped, how many were used of each person, and how well it expects to work.

To add or remove somebody, change the folder and run it again with everybody: a model cannot be changed. If something
fails, the model that existed before is kept.

If the two percentages of the last line are poor (less than 150 together), it says so. The way to improve them is
[more and better photos](photos.md).

## identify

```bash
faces identify PHOTO --model FILE [--draw FILE] [--json]
```

Prints one line for each face of the photo:

```text
s2: x 12 y 27 w 73 h 73 distance 0.560
unknown: x 3 y 36 w 73 h 73 distance 1.019 (closest: s5)
```

| Part | Meaning |
|---|---|
| `s2` or `unknown` | the name, or `unknown` if the distance is above the threshold of the model |
| `x y w h` | where the face is, in pixels, from the top left corner |
| `distance` | how different it is from the closest enrolled photo, from 0 to 2. It is not a probability |
| `closest` | who is the most similar, even so. Don't take it as an answer |

If there are no faces, it prints `No face was found`.

## detect

```bash
faces detect PHOTO [--draw FILE] [--json]
```

Finds the faces, without names, and needs no model. The best ones come first:

```bash
faces detect dataset/samples/raw_validacao_analise/seinfeld.pgm
```

```text
x 202 y 136 w 58 h 58 score 0.268 windows 51
x 72 y 90 w 73 h 73 score 0.230 windows 58
x 370 y 134 w 58 h 58 score 0.202 windows 41
x 292 y 186 w 58 h 58 score 0.151 windows 15
x 89 y 150 w 30 h 30 score 0.137 windows 3
```

The photo has four people. The last box is a mistake: it was found in only 3 windows, and with `--min-windows 4` it is gone.

## Options

| Option | In | Meaning | Default |
|---|---|---|---|
| `--model FILE` | `enroll`, `identify` | the model to write or to read | needed |
| `--min-face PIXELS` | all | side of the smallest face to look for. Larger is faster. Never less than 24 | 5% of the shorter side of the photo |
| `--min-windows N` | all | ignores the faces found in fewer windows. More finds fewer faces, with fewer mistakes | 3 |
| `--draw FILE` | `identify`, `detect` | saves the photo with the faces marked, and the names in `identify`. The extension gives the format | |
| `--json` | `identify`, `detect` | prints JSON | |

## JSON

```bash
faces identify dataset/att_faces/s2/9.pgm --model my.npz --json
```

```json
{
  "photo": "dataset/att_faces/s2/9.pgm",
  "faces": [
    {
      "x": 12,
      "y": 27,
      "w": 73,
      "h": 73,
      "score": 0.12745696954623562,
      "windows": 16,
      "name": "s2",
      "distance": 0.5601312869671101,
      "closest": "s2"
    }
  ]
}
```

`name` is `null` for somebody unknown. `detect` doesn't have `name`, `distance` and `closest`. If no face was found, `faces`
is an empty list.

## Errors

They go to the standard error, and start with `faces:`.

| Exit code | Meaning |
|---|---|
| 0 | it worked, even if no face was found |
| 1 | something could not be read, written or learnt, such as `faces: nothing.jpg does not exist` |
| 2 | the options are wrong |
