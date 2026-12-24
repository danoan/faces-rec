# Getting started

## Install

You need Python 3.8 or newer, and `g++` for the detector. On Ubuntu: `sudo apt install g++ python3-venv`.

```bash
git clone https://github.com/danoan/faces-rec.git
cd faces-rec
python3 -m venv venv
source venv/bin/activate
pip install .
```

This installs the `faces` command, and the `facerec` and `facedetect` packages. It can take a few minutes, because it
compiles the C++ code.

## Get some faces

To try it without your own photos, use the AT&T faces: 40 people, with 10 photos each (4 MB).

```bash
mkdir -p dataset/att_faces
curl -Lo att_faces.zip https://www.cl.cam.ac.uk/Research/DTG/attarchive/pub/data/att_faces.zip
unzip -q att_faces.zip -d dataset/att_faces
```

The people are the folders `s1` to `s40`. Take the first 5 photos of 10 of them, and keep the others to test:

```bash
for p in 1 2 3 4 5 6 7 8 9 10; do
    mkdir -p people/s$p
    cp dataset/att_faces/s$p/[1-5].pgm people/s$p/
done
```

## Learn the people

```bash
faces enroll people --model my.npz
```

```text
s1: 5 photos
s10: 5 photos
s2: 5 photos
...
10 people saved in my.npz
Tested with these same photos, taking some of them out: it named 65% of the faces of these people right, and refused 88% of the strangers.
```

The last line is what to expect from this database. [Choosing the photos](photos.md) tells how to improve it.

## Identify

A photo of `s2` that was not enrolled:

```bash
faces identify dataset/att_faces/s2/9.pgm --model my.npz
```

```text
s2: x 12 y 27 w 73 h 73 distance 0.560
```

Person `s30`, who is not in the database:

```bash
faces identify dataset/att_faces/s30/4.pgm --model my.npz
```

```text
unknown: x 3 y 36 w 73 h 73 distance 1.019 (closest: s5)
```

It also makes mistakes. Here `s4` is not recognised, and the stranger `s20` is given the name of `s5`:

```bash
faces identify dataset/att_faces/s4/10.pgm --model my.npz
faces identify dataset/att_faces/s20/1.pgm --model my.npz
```

```text
unknown: x 34 y 38 w 58 h 58 distance 1.046 (closest: s3)
s5: x 26 y 36 w 58 h 58 distance 0.815
```

## With your own photos

Make a folder with one folder for each person inside, named after them, and put their photos there. The rest is the same.

```text
people/
    Ana/
        beach.jpg
        birthday.jpg
    Bruno/
        1.jpg
        2.jpg
```
