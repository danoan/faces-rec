# Overview

The recognition tells **whose face it is**. You give it photos of some people, it learns them, and then it names the faces
of other photos, or says that they are of somebody unknown. The method is called *eigenfaces*.

There are three ways to use it. All use the same code:

- the [`faces` command](command.md), from the terminal
- the [Python API](python-api.md)
- the [HTTP API](http-api.md), for programs in any language

To understand how it works, start with [the lesson](lesson/index.html): it needs no programming, and runs the real code in the browser.

```bash
faces enroll people/ --model my.npz          # learn the people
faces identify photo.jpg --model my.npz      # tell who is in a photo
```

!!! warning "Not for security"
    This is a classical method, from 1991, good to learn from and to experiment with. It often says "unknown" for people that
    it knows, and sometimes gives a wrong name. See [how well it works](measuring.md) before you count on it, and don't use it
    to decide who can enter somewhere.

## What is where

| Part | What it does |
|---|---|
| `libs/facerec` | The recognition library, in Python. It receives faces that are already found |
| `libs/facedetect` | Finds the faces in the photos. It comes trained |
| `apps/faces` | The `faces` command, which joins the two |
| `apps/server` | The `faces-server` service, for the [HTTP API](http-api.md) |
| `apps/lesson-recognition` | The code of [the lesson](lesson/index.html) |
| `apps/faces/evaluate.py` | [Measures](measuring.md) everything, from the photo to the name |
| `experiments/eigenfaces` | [Experiments](experiments.md) with plain eigenfaces, apart from the command |

You don't have to train the detector to recognise people. If you want to, that is in
[another documentation](https://danoan.github.io/faces-rec/detection/).

## How it works

**1. Prepare each face.** The face is cut from the photo, made 32 x 32 pixels, and its lighting is evened out. Each face is
now a list of 1024 numbers.

**2. Find the eigenfaces.** The average of all the faces is subtracted from each one. What is left is how each face differs
from the average. The *eigenfaces* are the main ways in which the faces differ, from the most to the least important. They
have the size of a face, and any face of the database is the average plus some amount of each of them.

**3. Describe each face with few numbers.** Instead of 1024 pixels, a face becomes how much it has of each eigenface: at most
80 numbers. Each eigenface is made to count the same. Otherwise the first ones, which are mostly the lighting, would decide
everything.

**4. Compare.** To identify a face, it is described in the same way, and compared with each photo that was enrolled. The
*distance* goes from 0, the same photo, to 2. The closest photo tells the name.

**5. Refuse strangers.** Somebody is always the closest, even to a stranger. So if the distance is above a **threshold**, the
answer is "unknown".

## How the threshold is chosen

It is different for each database, so `enroll` chooses it with your own photos. It hides a fifth of the people, who play
the strangers, and one photo of each of the others, who play the known people. It repeats this until everybody was a stranger
once, and takes the threshold that best does both things: naming the known ones, and refusing the strangers.

This also gives an estimate of how well it will work, which `enroll` prints. With only
one photo of each person nobody can be tested, so the threshold is a guess, and `enroll` says that it doesn't know. See
[how many photos](photos.md#how-many) are needed.
