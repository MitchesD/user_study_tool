# User Study Tool

A desktop application for pairwise image-comparison user studies. Each trial
shows two images side by side; the participant picks the better one or
"No preference". The chosen image is mirrored in a second window meant for a
separate display.

## Requirements

- C++20 compiler
- CMake 3.21 or newer
- Qt 6 (Widgets) — on Ubuntu: `qt6-base-dev`
- Optional: `qt6-image-formats-plugins` for TIFF and WebP images

## Build and run

```bash
cmake -S . -B build
cmake --build build -j
./build/user_study_tool [dataset-folder]
```

## Dataset layout

A dataset is a folder whose subfolders each hold exactly two images:

```
dataset/
  trial_001/  a.png  b.png
  trial_002/  a.png  b.png
  results/            <- created by the app, never treated as a trial
  evaluation.csv      <- created by "Evaluate results"
```

Subfolders without exactly two readable images are skipped with a warning.

## Running a study

1. **Open dataset…** (or **Recent**, which keeps the last 10 datasets).
2. Fill in the participant dialog: a unique ID is generated, gender and age are
   required.
3. For each trial, select an image or **No preference**, then press **Next**.
   The selection can be changed freely until Next is pressed; there is no way
   back afterwards.
4. The study ends after the last trial, or earlier with **Finish now**.
5. **New participant…** starts the next person on the same dataset.

Trial order and left/right placement are randomised for every participant.
File and folder names are never shown to the participant.

### Keyboard

| Key | Action |
|---|---|
| ← / → | Select left / right image |
| ↓ | Select "No preference" |
| ↑ | Return from "No preference" to the previously selected image |
| Enter / Space | Next |
| F11 | Toggle fullscreen of the selected-image window |
| Esc | Leave fullscreen (in the selected-image window) |

### Selected-image window

Shows the currently selected image on a black background. **Fullscreen
preview** makes it borderless fullscreen; with several displays connected you
are asked which one to use.

## Results

Each participant gets `results/<participant ID>.csv` in the dataset folder,
written row by row as they answer:

`participant_id, gender, age, trial_index, trial_folder, left_image,
right_image, chosen_image, chosen_side, decision_time_ms, timestamp`

- `chosen_side` is `left`, `right` or `neutral` (`chosen_image` is empty for
  neutral).
- `decision_time_ms` is the time from the trial appearing to the last
  selection.

## Evaluation

**Evaluate results** aggregates all participant files of the open dataset into
`evaluation.csv` in the dataset folder (replaced on every run), one row per
trial.

Because left/right is randomised, answers are scored by image, not by screen
side: the image whose file name sorts first is **A = −1**, the other is
**B = +1**, and "No preference" is **0**.

Columns: `trial_folder, image_a_minus1, image_b_plus1, n, count_a,
count_neutral, count_b, mean, std_dev, std_error, median, sign_test_p,
mean_decision_time_ms`

- `std_dev` is the sample standard deviation (blank for a single answer).
- `sign_test_p` is a two-sided exact sign test of A vs B, ignoring neutral
  answers.

## Settings

The recent-datasets list and the light/dark mode choice are stored in
`~/.config/user_study_tool/user_study_tool.conf`.
