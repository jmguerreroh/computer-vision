# Chapter 5 · The histogram

[Versión en español](../es/05_histogram.md) · [Guide index](README.md)

Guide to the examples of chapter 5 of the book. Each section covers one example of the [`05_histogram`](../../05_histogram/) folder: what it does, how to run it, what output to expect, how it works and what to try next. The commands are written from the root of the repository, with the examples already configured as the [installation guide](installation.md) explains.

| Example | What it does | Book section |
|---------|--------------|--------------|
| [05_01](#05_01) | Equalizes a color image three ways and counts the levels each one leaves | *Histogram equalization* |
| [05_02](#05_02) | Compares color histograms with the four metrics of the book | *Histogram comparison* |
| [05_03](#05_03) | Matches the histogram of an image to that of another and measures whether they get closer | *Histogram matching* |

<a id="05_01"></a>
## 05_01 · Histogram equalization

Code: [`05_01_histogram_equalization`](../../05_histogram/05_01_histogram_equalization/main.cpp)

Draws the histogram of the three channels of a color image, equalizes each channel separately, then equalizes only the V channel of the image converted to HSV and, last, applies CLAHE to that same channel. It ends by counting how many distinct gray levels each method leaves.

### Build and run

```bash
cmake --build vision_examples/build --target 05_01_histogram_equalization   # or: make, in the example folder
cd vision_examples/bin
./05_01_histogram_equalization                   # building_facade.png
./05_01_histogram_equalization my_photo.jpg      # any color image
```

Six windows open: the image and its histogram, before and after equalizing the three channels, and the results of equalizing only V and of CLAHE. Any key closes them.

### What to look at

```
=== Histogram Equalization Demo ===
Image: 1448x1086 pixels

Distinct gray levels
  original: 249
  global equalization: 162
  CLAHE: 256
```

- **Equalizing the three channels shifts the colors.** Each channel gets its own transformation, so the proportions between them change and the hues move. Compare *Equalized Image* with *Equalized V channel only*: the second one gains the same contrast and keeps the colors.
- **Equalization loses levels.** The transformation is monotonic but not injective: several input levels end up in the same output level, and the 249 levels drop to 162. The histogram covers the whole range, with gaps between the bars.
- **CLAHE is not one transformation but many.** Each tile gets its own, so the same input level can end up in different output levels, and the count can even grow (256 here).

### How it works

The histogram of each channel comes from `cv::calcHist`:

```cpp
void cv::calcHist(const cv::Mat * images, int nimages, const int * channels,
                  cv::InputArray mask, cv::OutputArray hist, int dims,
                  const int * histSize, const float ** ranges,
                  bool uniform = true, bool accumulate = false);
```

- `images`, `nimages`, `channels`: the input images and which channel of each is counted. The signature takes several images and channels because the same function builds histograms of more than one dimension.
- `mask`: optional, to count only a region. With `cv::Mat()` every pixel counts.
- `dims` and `histSize`: the number of dimensions and the number of bins of each. Here, one dimension and 256 bins, one per level.
- `ranges`: the range of each dimension, `[0, 256)` for 8 bits.
- `accumulate`: if true, the previous histogram is not cleared, which adds up the histograms of several images.

The equalization itself is a single call, and it only takes single-channel images:

```cpp
void cv::equalizeHist(cv::InputArray src, cv::OutputArray dst);
```

That is why the example splits the image into planes (`cv::split`), equalizes each one and merges them back (`cv::merge`), and why the version that keeps the color converts to HSV first and equalizes only V.

CLAHE is an object configured once and applied as many times as needed:

```cpp
cv::Ptr<cv::CLAHE> clahe = cv::createCLAHE(2.0, cv::Size(8, 8));
clahe->apply(v_channel, v_channel);
```

- `clipLimit` (2.0): it is not a count but a multiple of the mean height of the bars of the tile. With 2, whatever exceeds twice that mean is clipped and redistributed before computing the cumulative histogram, so that a flat area (a sky, a wall) is not stretched without limit. Usual values: 2 to 4.
- `tileGridSize` (8 × 8): number of tiles. With more tiles, the adaptation is more local.

### Things to try

1. Equalize the L channel of Lab instead of the V of HSV. Is there any visible difference?
2. Change `clipLimit` to 1, 4 and 40, and `tileGridSize` to 2 × 2 and 16 × 16. With which values does the noise of the uniform areas become visible?
3. Run it on an image that already has good contrast. How many levels does the global equalization lose there?
4. Pass `cv::calcHist` a mask that keeps only the upper half of the image and compare the two histograms.
5. Run it on `../../data/test_chart.png`, the book's test chart, and look at the gray wedges (row 2, column 1 of the chart): sixteen steps on top and a continuous ramp below. What does global equalization do to each half, and what does CLAHE do?
6. Measure the V channel with `cv::meanStdDev` before equalizing it, after the global equalization and after CLAHE: the mean tells how bright the image is, and the standard deviation, how much contrast it has. Repeat it with `hand_dark.jpg` and `coins.png`. Why does the global equalization end up with almost the same two values in all three images, and CLAHE does not?

<a id="05_02"></a>
## 05_02 · Histogram comparison

Code: [`05_02_histogram_comparison`](../../05_histogram/05_02_histogram_comparison/main.cpp)

Compares the color histogram of an image with that of itself, of its own lower half and of two other images, with the four metrics of the book, and prints the results as a table.

### Build and run

```bash
cmake --build vision_examples/build --target 05_02_histogram_comparison   # or: make, in the example folder
cd vision_examples/bin
./05_02_histogram_comparison                 # the three hand_*.jpg of data/
./05_02_histogram_comparison my_folder/      # a folder with three images of those names
```

Five windows open: the four images and their hue histograms side by side. Any key closes them.

### What to look at

```
Comparison Results (Base vs Others):
-----------------------------------------------------------------
Method         Self        Half        Test1       Test2
-----------------------------------------------------------------
Correlation    1.0000      0.8804      0.2046      0.0665
Chi-Square     0.0000      0.3284      181.6744    80.1495
Intersection   1.0000      0.7500      0.3151      0.0908
Bhattacharyya  0.0000      0.2379      0.6798      0.8742
-----------------------------------------------------------------
```

- **The image against itself is the control**: each metric gives its perfect value (correlation and intersection 1, chi-square and Bhattacharyya 0).
- **Its lower half scores high but not perfect**: two fragments of the same scene share their colors without being identical.
- **Two of the metrics improve as they grow and two as they shrink**, and on very different scales: the chi-square has no upper bound.
- **Three of the four order the images the same way** (self, half, test 1 and test 2). The chi-square swaps the last two because it divides each difference by the bin of the base image. A single bin, which holds one pixel in the base and 6% of the image in test 1, adds up 142 of the 182 points: one almost empty bin is enough to dominate the sum.
- **The intersection reads as a percentage.** With the histograms normalized to add up to 1, it is the fraction of the pixels whose color the two images share: 75% with the lower half and 9% with test 2.
- **The dark hand is the same hand, and yet it scores the worst** in three of the four metrics. With so little light, hue and saturation stop being reliable: they come from very small values, where the noise weighs as much as the color. The H-S histogram holds up against a moderate change of light (proposal 3), not against such an underexposed photo.

### How it works

The histograms are not of intensity but two-dimensional, of hue and saturation: 50 × 60 bins over the image converted to HSV (hue in [0, 180), saturation in [0, 256)). They describe color better than a gray histogram and stand up better to changes of illumination, which mostly move V.

```cpp
cv::calcHist(&hsv, 1, channels /* {0, 1} */, cv::Mat(), hist, 2, hist_size, ranges);
cv::normalize(hist, hist, 1, 0, cv::NORM_L1);     // the bins add up to 1
```

The comparison is one call:

```cpp
double cv::compareHist(cv::InputArray H1, cv::InputArray H2, int method);
```

- `H1`, `H2`: the two histograms, of the same size and type, as returned by `cv::calcHist`, and normalized the same way.
- `method`: the metric, one of `cv::HISTCMP_CORREL`, `cv::HISTCMP_CHISQR`, `cv::HISTCMP_INTERSECT` or `cv::HISTCMP_BHATTACHARYYA`.
- It returns the similarity or the distance of the chosen metric: the correlation and the intersection improve as they grow, and the chi-square and the Bhattacharyya distance as they shrink.

### Things to try

1. Normalize the histograms by their highest bin (`cv::normalize(hist, hist, 0, 1, cv::NORM_MINMAX)`) and run it again. Which metrics change, and which ones do not?
2. Use only the hue (a 1-D histogram of 50 bins). Does the order of the images change?
3. Darken the base image to half (`convertTo` with `alpha = 0.5`) and compare it with the original, first with the H-S histogram and then with a gray histogram. Which of the two is more robust to the change of light?
4. Change the number of bins to 10 × 10 and to 180 × 256. What happens to the chi-square of the lower half?

<a id="05_03"></a>
## 05_03 · Histogram matching

Code: [`05_03_histogram_matching`](../../05_histogram/05_03_histogram_matching/main.cpp)

Transforms a source image so that its histogram approaches that of a reference image, and then measures with the four metrics of `cv::compareHist` whether the result really is closer to the reference than the source was. OpenCV has no function for the matching, so the example builds it from three pieces it does have.

### Build and run

```bash
cmake --build vision_examples/build --target 05_03_histogram_matching   # or: make, in the example folder
cd vision_examples/bin
./05_03_histogram_matching                              # aerial_view_hazy.png towards building_facade.png
./05_03_histogram_matching source.png reference.png     # any two images
```

Both images are read in gray. Three windows open (source, reference and result), and any key closes them.

### What to look at

```
Distance to the reference histogram:
----------------------------------------------------------
Metric          Source        Result        Better
----------------------------------------------------------
Correlation     0.0116        0.7028        higher
Chi-Square      145.4816      0.2276        lower
Intersection    0.3931        0.6407        higher
Bhattacharyya   0.6222        0.4419        lower
----------------------------------------------------------

Distinct gray levels: source 150 -> result 135 (reference has 249)
```

This is the table of the book. The source is the aerial view with a haze that squeezes its histogram into a high band, from 100 to 249. Aerial image: derived from PNOA 2023, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) scne.es.

- **The four metrics agree that the result is closer to the reference, but not on how much.** The chi-square drops by a factor of more than 600, because the source leaves almost empty many levels that the reference does occupy, while the Bhattacharyya distance only goes from 0.62 to 0.44. It compares square roots of probabilities, so the empty bins the matching leaves (the comb in the histogram of the result) weigh heavily on it.
- **The matching merges levels and never creates new ones**: 150 levels in the source, 135 in the result.

### How it works

The matching is T = CDF<sub>ref</sub>⁻¹ ∘ CDF<sub>src</sub>, built in three steps:

1. `cv::calcHist` gives the histogram of each image. Both are divided by their number of pixels before being accumulated, so that images of different size can be compared.
2. For every source level `r`, the table takes the reference level `z` whose cumulative value is closest to that of `r`. Discrete cumulative histograms are step functions with no exact inverse, hence "closest".
3. `cv::LUT` applies the table, one lookup per pixel.

```cpp
cv::Mat buildMatchingLUT(const cv::Mat & source, const cv::Mat & reference);
```

It returns a 1 × 256 table of type `CV_8U`, the kind `cv::LUT` expects. Since the result is a table, transforming the image costs the same as any other pixel-by-pixel operation, however much work it took to compute it.

The comparison uses `cv::compareHist` with the four methods (`cv::HISTCMP_CORREL`, `cv::HISTCMP_CHISQR`, `cv::HISTCMP_INTERSECT` and `cv::HISTCMP_BHATTACHARYYA`). Its parameters are explained in [05_02](#05_02).

### Things to try

1. Use the original aerial view, without haze, which is already close to the reference: `./05_03_histogram_matching ../../data/aerial_view.png ../../data/building_facade.png`. Do the four metrics still agree? Why is the Bhattacharyya distance the one that suffers most?
2. Swap the images: match the facade to the aerial view. Is the table the inverse of the previous one?
3. Match an image to itself. What table comes out, and why?
4. Replace the "closest level" of step 2 by the first reference level whose cumulative value is not smaller (`>=`). Does the result change?
5. Compare the histograms with 32 bins instead of 256. Which metrics change the most, and why?

---

[Guide index](README.md) · [Versión en español](../es/05_histogram.md)
