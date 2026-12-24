# Preparing the images

## The folders

The trainer needs photos of faces, already cropped, and photos **without any face**:

```text
dataset/24x24/lfw_sun/
    training_images/
        faces/                    cropped faces, all of the same size (24x24 here)
        non_faces/                photos of any size, without faces
    validation_images/
        faces/
        non_faces/
    test_images/                  only for evaluate
        faces/                    whole photos
        non_faces/
        labels_faces.txt
        labels_non_faces.txt
```

- **Faces** must have exactly the size given by `-a` and `-b`. The trainer stops if one does not.
- **Scenes** are cropped by the trainer itself, at many positions and scales. A few thousand photos give millions of crops.
- Subfolders are read too. Any format that ImageMagick reads is accepted.

!!! danger "A scene with a face in it damages the training"
    The trainer keeps looking for the scenes that fool the cascade, so a face hidden among them is sure to be found, and
    the cascade learns to refuse it.

## With LFW and SUN2012

`prepare_dataset.py` builds all of this from two public sets. The cascade of the library was trained with them.

| File | What it has | Size | Where to put it |
|---|---|---|---|
| `lfw.tgz` | Labeled Faces in the Wild, photos of faces ([Figshare](https://ndownloader.figshare.com/files/5976018)) | 180 MB | unpacked, in `dataset/lfw` |
| `SUN2012pascalformat.tar.gz` | SUN2012, annotated photos of places ([copy on Hugging Face](https://huggingface.co/datasets/Linpeng502502/SUN2012pascalformat)) | 6.3 GB | in `dataset/downloads`, not unpacked |

The copy of SUN2012 was put there by a user, not by the authors, and has no official checksum.

From the root of the repository:

```bash
python3 apps/training/prepare_dataset.py faces  dataset/lfw dataset/24x24/lfw_sun
python3 apps/training/prepare_dataset.py scenes dataset/downloads/SUN2012pascalformat.tar.gz dataset/24x24/lfw_sun
```

| Folder | Faces | Scenes |
|---|---|---|
| training | 14,474 (half are mirrored copies) | 7,225 |
| validation | 1,363 | 1,558 |
| test | 400 | 400 |

What the script takes care of:

- A person, or a photo of a place, is only in one of training, validation and test.
- At most 8 photos of each person are used.
- The crops are slightly off-centre and of slightly different sizes, like the windows of the detector.
- Only the places where nobody was annotated are used. Photos with statues, posters or screens are left out too.

## With your own images

Build the same folders, with faces cropped to a square and resized to 24x24. Put the photos of one person in training or
in validation, never in both: otherwise the rates look better than they are. Then
[write a settings file](settings.md#settings-file) that points to them.

## Labels for `evaluate`

A text file with one face on each line: the image, then the left, top, right and bottom of the face, in pixels.

```text
# lines that start with # are ignored
photo.pgm 68 89 142 170
photo.pgm 201 120 270 195
empty_street.pgm
```

- The image is relative to the folder of the labels file, and cannot have spaces in its name.
- An image with several faces has several lines. One without faces has only its name.
