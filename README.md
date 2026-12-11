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
  trial_001/  scene.png  scene_ours.png
  trial_002/  scene.png  scene_ours.png
  results/            <- created by the app, never treated as a trial
  evaluation*.csv     <- created by "Evaluate results"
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

**Evaluate results** aggregates all participant files of the open dataset and
writes three files into the dataset folder (replaced on every run).

Every trial is expected to compare the new method against an old one: the new
method's image must have **`ours`** in its file name (case-insensitive), the
other image must not. Because left/right is randomised, answers are scored by
image, not by screen side:

| Answer | Score |
|---|---|
| chose the `ours` image | +1 |
| No preference | 0 |
| chose the other image | −1 |

A positive mean means the new method was preferred. Trials that do not have
exactly one `ours` image are left out and reported.

### `evaluation.csv` — one row per trial

`trial_folder, image_other_minus1, image_ours_plus1, n, count_other,
count_neutral, count_ours, mean, std_dev, std_error, median, ours_share,
ours_share_ci95_low, ours_share_ci95_high, sign_test_p, sign_test_p_holm,
mean_decision_time_ms, median_decision_time_ms`

- `std_dev` is the sample standard deviation (blank for a single answer).
- `ours_share` is ours / (ours + other), with a 95% Wilson interval.
- `sign_test_p` is a two-sided exact sign test of ours vs other, ignoring
  neutral answers; `sign_test_p_holm` is the same after Holm correction across
  all trials.

### `evaluation_participants.csv` — one row per participant

`participant_id, gender, age, trials_answered, count_other, count_neutral,
count_ours, mean_score, neutral_share, left_share, median_decision_time_ms`

Useful for quality control: a very high `neutral_share`, a `left_share` near 0
or 1, or a very low median decision time can indicate a participant who was
not paying attention.

### `evaluation_summary.csv` — overall result

The headline question, "is the new method preferred overall?", is answered
with each participant's mean score as one observation:

- `mean_participant_score` with its standard deviation and a 95% bootstrap
  confidence interval (10 000 resamples, fixed seed).
- `wilcoxon_p`: two-sided Wilcoxon signed-rank test of the participant scores
  against zero. Exact for up to 20 participants with a non-zero score, normal
  approximation with tie and continuity correction beyond that.
- `position_bias_p`: two-sided binomial test of left vs right picks on screen.
- Answer totals, the share of neutral answers and the number of answers left
  out as unscorable.

## Settings

The recent-datasets list and the light/dark mode choice are stored in
`~/.config/user_study_tool/user_study_tool.conf`.
