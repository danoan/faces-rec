# Experiments

`experiments/eigenfaces` has the experiments that started this project, with **plain** eigenfaces: the whole photo is
compared, no face is looked for, and all eigenfaces keep their own weight. They help to understand the method. The `faces` command
doesn't use them, but the calculation of the eigenfaces is the same, from `libs/facerec`.

```bash
cd experiments
python3 -m eigenfaces
```

They need `numpy` and `pillow`, already there after `pip install .`. The experiments 2 and 3 also need the
[AT&T faces](getting-started.md#get-some-faces) in `dataset/att_faces`.

| Experiment | What it does | Result |
|---|---|---|
| 1 | 2 people, 2 photos of each. Identifies these 4 photos, and one new photo of each person | 83% right |
| 2 | the 40 people of AT&T, 8 photos of each. Identifies the other 2 of each | 99% right |
| 3 | 30 people, 7 photos of each, and a threshold chosen with 5 other people. Identifies 2 photos of each, and 5 strangers | 82% of the known named right, 98% of the strangers refused |

Experiment 3 also draws each photo beside the closest one, in `saida.png`, in the current folder.

!!! note "Why is this better than the faces command?"
    It isn't: the problem is easier. The AT&T photos all have the same framing and the same dark background, so whole photos
    can be compared. There are also more photos of each person. In other photos, the face has to be found first, and the
    distances of plain eigenfaces are mostly about the light. See [how well it works](measuring.md).
