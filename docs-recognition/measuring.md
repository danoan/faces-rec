# How well it works

It depends on the photos. With posed photos it is useful to play with. With photos of any day, it recognises few people:

| | AT&T | LFW |
|---|---|---|
| Photos | posed, dark background | from the press, any light and pose |
| People in the database, with 5 photos each | 30 | 20 |
| Known people: named right | **63%** | **11%** |
| Known people: given a wrong name | 4% | 5% |
| Known people: said to be unknown | 34% | 85% |
| Strangers: refused | **90%** | **92%** |
| The closest person is the right one, ignoring the threshold | 78% | 32% |

When it isn't sure, it says "unknown". That is why wrong names are few even when little is recognised. You can
[change the threshold](python-api.md#change-the-threshold) to name more people, with more mistakes.

These numbers are of the whole program, from the photo to the name. The photos where the detector didn't find one main face
are left out: 7 of 400 in AT&T, and 27 of 395 in LFW.

## Measure it yourself

From the root of the repository, after `pip install .`:

```bash
python3 apps/faces/evaluate.py dataset/att_faces --people 30
```

```text
40 people. One main face was found in 393 of 400 photos
30 people with 5 photos each, average of 20 draws
The closest person is the right one: 78%
Known people: 63% named right, 4% given the name of somebody else, 34% said to be unknown
Strangers: 90% refused
What enroll said to expect: 58% named right, 93% of the strangers refused
```

It takes about a minute, and uses all the processors but one. It draws 20 times who is in the database and which photos are
enrolled. The other photos of these people have to be named, and the ones of everybody else refused. The last line is what
`enroll` would have said, so you can see if its estimate is good.

For LFW, [get the photos](https://danoan.github.io/faces-rec/detection/images/#with-lfw-and-sun2012) in `dataset/lfw`, and run:

```bash
python3 apps/faces/evaluate.py dataset/lfw --only-lfw-test
```

`--only-lfw-test` leaves out the people that were used to train the detector or to choose how faces are compared. Without it the
result would look better than it is.

## With your own photos

Use a [folder of people](photos.md#the-folders). It needs more people than `--people`, because some have to be strangers, and
more photos of each one than `--photos`, because some have to be tested.

| Option | Meaning | Default |
|---|---|---|
| `--people` | how many people are in the database | 20 |
| `--photos` | how many photos of each are enrolled | 5 |
| `--repeat` | how many times it draws the people and photos | 20 |
| `--max-photos` | photos of each person that are used, at most | 12 |
| `--only-lfw-test` | only for LFW, see above | |
