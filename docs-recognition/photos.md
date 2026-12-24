# Choosing the photos

The photos decide how well the recognition works, more than any option.

## The folders

```text
people/
    Ana/            the name of the folder is the name of the person
        1.jpg       any name
        2.png
    Bruno/
        ...
```

- Names that start with a dot, files that are not inside the folder of a person, and folders inside it are ignored.
- The photos can be in any format that Pillow reads, such as JPEG, PNG, PGM or WebP. The HEIC photos of some phones have to be
  converted first.
- Photos are turned as the camera says, and colours are not used.

## How many

| Photos | What happens |
|---|---|
| one of each person, two people | an error: there is nothing to compare |
| one of each person, three people or more | it works, but nobody knows how well |
| two of each person, three people or more | the threshold is tested, and `enroll` says what to expect |
| five of each person, ten people or more | the estimate starts to mean something. The [measurements](measuring.md) use five photos too |

With two people, three photos of each are needed for the estimate. With so few people it says little, because there is
almost nobody to play the strangers.

## Which ones

- **One person in each photo.** Somebody small behind is ignored, but if two faces matter the photo is skipped.
- **Looking at the camera.** The detector finds faces from the front, not from the side.
- **Even light.** Contrast is corrected, but not a shadow on half of the face.
- **Different days and expressions**, if the photos to identify are like that. Five photos taken in a row are almost the same one.
- **Like the ones to identify.** Studio photos don't help much to recognise people in the street.

## The photos that are skipped

`enroll` goes on without the photos that it cannot use, and says which and why:

| Message | What to do |
|---|---|
| `no face was found` | use a photo from the front, or look for smaller faces with `--min-face` |
| `there is more than one face` | cut the photo, or ask for more certain faces with `--min-windows` |
| `could not be read as a photo` | the file is damaged, is not a photo, or has a format that Pillow doesn't read |

To see what was found in a photo, draw it:

```bash
faces detect people/Ana/1.jpg --draw marked.png
```

## Before you enroll people

The photos and the [model file](model.md) tell who somebody is. Ask the people first. In many places the law treats this
data in a special way.
