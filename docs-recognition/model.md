# The model file

`faces enroll` makes one file, and `faces identify` needs only that file, not the photos. The one of
[Getting started](getting-started.md), with 50 photos, has 206 KB.

It is a NumPy `.npz` file. The extension can be another one, and nothing is added to the name that you give.

| Array | Size, with 50 photos | What it is |
|---|---|---|
| `version` | | `faces-rec-model-1` |
| `names` | 50 | whose each face is |
| `face_shape` | 2 | size of the faces, 32 x 32 |
| `mean` | 1024 x 1 | the average face |
| `axes` | 1024 x 24 | the eigenfaces, each divided by the square root of its eigenvalue |
| `vectors` | 24 x 50 | the faces, described with the eigenfaces |
| `threshold` | | distance above which a face is of somebody unknown |
| `expected` | 2 | `expected_known` and `expected_unknown` |
| `n_eigenfaces` | | the maximum that was asked for |

To look inside:

```python
import numpy as np

with np.load("my.npz") as model:
    for name in model.files:
        print(name, model[name].shape)
```

## Good to know

- **It is personal data.** It has the names of the people, and something close to their faces can be drawn again from
  it. Keep it as carefully as the photos. That is also why it shouldn't be committed to a public repository.
- **It is safe to open** a model that somebody sent you: it is read without `pickle`, so it cannot run code. A file that is
  not a model, or is damaged, gives an error.
- **Make it again** if the detector or the way of preparing the faces changes, because the old faces were prepared in
  the old way.
