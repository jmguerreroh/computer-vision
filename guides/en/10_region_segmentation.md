# Chapter 10 · Region segmentation

[Versión en español](../es/10_region_segmentation.md) · [Guide index](README.md)

Guide to the examples of chapter 10 of the book. Each section covers one example of the [`10_region_segmentation`](../../10_region_segmentation/) folder: what it does, how to run it, what output to expect, how it works and what to try next. The commands are written from the root of the repository, with the examples already configured as the [installation guide](installation.md) explains.

| Example | What it does | Book section |
|---------|--------------|--------------|
| [10_01](#10_01) | Compares a fixed threshold, Otsu, the triangle method and an adaptive threshold on the same image | *Thresholding* |
| [10_02](#10_02) | Binarizes with Otsu, labels the connected components and discards the noise by area | *Connected component labeling* |
| [10_03](#10_03) | Segments colors by hue with `cv::inRange`, using two ranges for red | *Color segmentation* |

The other route of the chapter, growing a region from a seed, is in [11_05](11_morphological_operations.md#11_05): `cv::floodFill` does it, with a mouse click as the seed.

<a id="10_01"></a>
## 10_01 · Thresholding

Code: [`10_01_threshold`](../../10_region_segmentation/10_01_threshold/main.cpp)

Converts an image to gray and thresholds it eight ways: the five fixed threshold types of `cv::threshold` with T = 127, the two automatic thresholds (Otsu and the triangle method) and the Gaussian adaptive threshold. It shows the results together in a grid, each panel with the threshold it used.

### Build and run

```bash
cmake --build vision_examples/build --target 10_01_threshold   # or: make, in the example folder
cd vision_examples/bin
./10_01_threshold                  # coins.png
./10_01_threshold my_photo.jpg     # any image, converted to gray
```

A single window opens, *Threshold Methods Comparison (global + adaptive)*, with a grid of 2 × 5 panels. The first row holds the original, BINARY, BINARY_INV, OTSU and TRIANGLE. The second, TRUNC, TOZERO, TOZERO_INV, the adaptive result and OTSU again, to compare it with the adaptive one. Any key closes it.

### What to look at

The program writes nothing to the console: everything is in the grid. The label of each panel carries the threshold used, `T=127` in the five fixed ones and the computed one in the two automatic ones. With `coins.png` they are `OTSU (T=171)` and `TRIANGLE (T=218)`.

- **Otsu and the triangle method choose very different thresholds.** Otsu looks for the threshold that best separates two modes, the coins and the background. The triangle method is meant for a histogram with a single mode and a tail, and here it cuts much higher, closer to the peak of the bright background.
- **With BINARY the coins come out black.** They are the dark part of the image, so they fall below the threshold. To get them in white, as the object, you need BINARY_INV, which is what [10_02](#10_02) uses.
- **TRUNC, TOZERO and TOZERO_INV do not binarize**: they keep the original level on one side of the threshold and only change the other side.
- **The adaptive threshold does not fill the coins.** With uniform lighting like that of this image a global threshold is enough. The adaptive one compares each pixel with its 11 × 11 surroundings, much smaller than a coin: it marks the edges and the texture, leaves the interior half done and sprinkles dots over the flat background, where noise is enough to fall below the local mean. Its ground is uneven lighting, where no global threshold works over the whole image.

### How it works

All the global thresholds come from the same function:

```cpp
double cv::threshold(cv::InputArray src, cv::OutputArray dst,
                     double thresh, double maxval, int type);
```

- `src`, `dst`: the gray image and the thresholded one, of the same size.
- `thresh`: the threshold T. Here, 127 for the five fixed types.
- `maxval`: the value given to the pixels that pass, 255.
- `type`: one of the five types (`cv::THRESH_BINARY`, `cv::THRESH_BINARY_INV`, `cv::THRESH_TRUNC`, `cv::THRESH_TOZERO`, `cv::THRESH_TOZERO_INV`). The flags `cv::THRESH_OTSU` and `cv::THRESH_TRIANGLE` are combined with the type through a bitwise *or*, and then the `thresh` argument is ignored.
- Returns the threshold used. For the fixed types it is `thresh` itself, and with Otsu or the triangle method, the one the method computed. The example's `applyThreshold` function writes that value on the label of each panel.

```cpp
double threshold = cv::threshold(gray, dst, 0, 255,
                                 cv::THRESH_BINARY | cv::THRESH_OTSU);
```

The adaptive threshold is a different function, because it does not compute one threshold but one per pixel:

```cpp
void cv::adaptiveThreshold(cv::InputArray src, cv::OutputArray dst,
                           double maxValue, int adaptiveMethod,
                           int thresholdType, int blockSize, double C);
```

- `maxValue`: the value of the pixels that pass, 255.
- `adaptiveMethod`: how the threshold of each neighborhood is obtained, `cv::ADAPTIVE_THRESH_MEAN_C` (mean) or `cv::ADAPTIVE_THRESH_GAUSSIAN_C` (mean weighted by a Gaussian). The example uses the Gaussian one.
- `thresholdType`: `cv::THRESH_BINARY` or `cv::THRESH_BINARY_INV`.
- `blockSize`: side of the neighborhood, odd and greater than 1. Here, 11. It must be larger than the objects to separate, or the object becomes its own background.
- `C`: constant subtracted from the local threshold. Here, 2. It sets how much a pixel has to stand out from its surroundings to count as object.

The thresholds are always applied to the full-size image. Each result is then reduced only once, with `cv::INTER_AREA`, so that the grid is no wider than 1600 pixels, and the label is written on the reduced panel: written before, it would shrink with it and be unreadable. The panels are joined with `cv::hconcat` (in a row) and `cv::vconcat` (one row on top of another).

### Things to try

1. Give `cv::adaptiveThreshold` a `blockSize` larger than a coin (for example, 301) and raise `C` to 10. Are the coins filled now? What happens to the dots in the background?
2. Replace `cv::ADAPTIVE_THRESH_GAUSSIAN_C` with `cv::ADAPTIVE_THRESH_MEAN_C`. Can you see any difference?
3. Make a version of `coins.png` with uneven lighting (multiply it by a left-to-right ramp) and run the example on it. Does any global threshold keep all the coins? And the adaptive one?
4. Run it on `../../data/building_facade.png`, whose histogram has no two clear modes. Which threshold does Otsu choose, and what does it separate?

<a id="10_02"></a>
## 10_02 · Connected components

Code: [`10_02_connected_components`](../../10_region_segmentation/10_02_connected_components/main.cpp)

Binarizes an image with Otsu's threshold, labels its connected components with 8-connectivity, prints the area, the centroid and the bounding box of each one, and discards those below a minimum area. It is the labeling of the book done with a single OpenCV call.

### Build and run

```bash
cmake --build vision_examples/build --target 10_02_connected_components   # or: make, in the example folder
cd vision_examples/bin
./10_02_connected_components                          # coins.png, minimum area of 100 pixels
./10_02_connected_components my_photo.png 500         # another image and another minimum area
```

The second argument is the minimum area in pixels. Six numbered windows open: the original (1), the gray image (2), the binary one (3), the labels with the *jet* color map (4), each component in a random color (5) and the original with the boxes, the centroids (red circles), the name `C<n>` and the area of the components that pass the filter (6). Any key closes them.

### What to look at

Only components 1 and 4 are reproduced. The others have the same format.

```
========================================
Connected Components Analysis
========================================
Reading image: ../../data/coins.png
Minimum area filter: 100 pixels

Otsu threshold value: 171

Found 10 components (excluding background)

========================================
Component Statistics:
========================================

Component #1:
  Area: 18474 pixels
  Centroid: (741, 254)
  Bounding Box: [665, 178, 154 x 154]
  Status: VALID
...
Component #4:
  Area: 1 pixels
  Centroid: (535, 260)
  Bounding Box: [535, 260, 1 x 1]
  Status: FILTERED (too small)
...

========================================
Summary:
  Total components: 10
  Valid components (area >= 100): 8
  Filtered components: 2
========================================
```

- **Ten components, eight coins.** The number of connected components is not the number of objects. The eight valid ones have between 18,474 and 44,683 pixels, and the other two are a single pixel each: specks left by the binarization.
- **The area filter is what counts the coins.** With these areas, any minimum between 2 and 18,474 pixels leaves the same eight. It is the quickest way to discard the noise.
- **The background is label 0.** The return value of `cv::connectedComponentsWithStats` counts it as one more component, which is why the program subtracts 1 before writing `Found 10`.

### How it works

The binarization uses Otsu, as in [10_01](#10_01), but inverted (`cv::THRESH_BINARY_INV`): the coins are the dark part of the image, and the labeling takes the non-zero pixels as object. Then a single call labels and measures:

```cpp
int cv::connectedComponentsWithStats(cv::InputArray image,
                                     cv::OutputArray labels,
                                     cv::OutputArray stats,
                                     cv::OutputArray centroids,
                                     int connectivity = 8,
                                     int ltype = CV_32S);
```

- `image`: the 8-bit binary image.
- `labels`: a matrix of the size of the image where each pixel holds the number of its region. Label 0 is the background, so the objects start at 1 and the return value counts one too many.
- `stats`: one row per region and five columns, accessed with `cv::CC_STAT_LEFT`, `cv::CC_STAT_TOP`, `cv::CC_STAT_WIDTH`, `cv::CC_STAT_HEIGHT` and `cv::CC_STAT_AREA`. The example reads them with `stats.at<int>(i, cv::CC_STAT_AREA)`.
- `centroids`: the center of mass of each region, in floating point (`centroids.at<double>(i, 0)` is x). The program prints it truncated to integers.
- `connectivity`: 4 or 8. Two objects that only touch diagonally are one with 8 and two with 4. The example uses 8.
- `ltype`: the type of the label matrix, `CV_32S`.

The loop goes through the labels from 1, prints the statistics of each one and skips those with an area below the minimum. Only those that pass are drawn in window 6. The random colors come from a `cv::RNG` seeded with `i * 12345`, so each component has the same color in windows 5 and 6 and in every run. Window 4 maps the labels to [0, 255] with `cv::normalize` and applies `cv::applyColorMap` with `cv::COLORMAP_JET`.

### Things to try

1. Replace `Config::CONNECTIVITY_8` with `Config::CONNECTIVITY_4` in the call (and in the line that prints it at the end). How many components come out now? Does the area of the coins change?
2. Run it on `../../data/coins_overlap.png`. How many coins does it count, and what happens to the ones that touch?
3. Pass a minimum area of 20000: `./10_02_connected_components ../../data/coins.png 20000`. Which coins are lost? Why is it risky to filter so close to the size of the objects?
4. Use `cv::THRESH_BINARY` instead of `cv::THRESH_BINARY_INV`. Which component becomes the largest?

<a id="10_03"></a>
## 10_03 · Color segmentation

Code: [`10_03_color_segmentation`](../../10_region_segmentation/10_03_color_segmentation/main.cpp)

Converts an image to HSV and selects with `cv::inRange` the pixels of four colors: orange, green and blue with one hue interval each, and red with two, because it sits on the seam of the hue. For each color it shows the mask and the image cut out by it, and prints how much of the image it covers. The ranges are those of the figures of the chapter.

### Build and run

```bash
cmake --build vision_examples/build --target 10_03_color_segmentation   # or: make, in the example folder
cd vision_examples/bin
./10_03_color_segmentation                  # smarties.png
./10_03_color_segmentation my_photo.jpg     # any color image
```

Nine windows open: the original and, for each color, the mask (*Mask Orange*, *Mask Green*, *Mask Blue*, *Mask Red (two ranges OR-ed)*) and the segmented image (*Segmented Orange*, etc.). Any key closes them.

### What to look at

```
=== HSV Color Segmentation ===
Image: 1351x1164 pixels
  Orange: hue [6, 20] -> 2.14624% of the image
  Green: hue [58, 82] -> 2.68587% of the image
  Blue: hue [100, 130] -> 3.50599% of the image
  Red: hue [0, 2] U [172, 179] (wrap-around!) -> 3.051% of the image

Note: the masks still contain small speckles. Chapter 11
introduces the morphological operations (opening/closing)
that are the standard tool for cleaning them up.

Press any key to exit...
```

- **Red needs two ranges.** Hue is an angle and red sits at 0, so its pixels fall at both ends of the axis, [0, 2] and [172, 179]. No single call to `cv::inRange` expresses that interval, so the example makes two and joins the masks with `cv::bitwise_or`. The other colors take a single call.
- **Red and orange are neighbors.** The low red interval ends at 2 and orange starts at 6. With a wider red, such as [0, 10], the orange balls get into the red mask: on the hue circle there is no cut that separates the two colors without getting some pixel wrong.
- **The percentages count pixels, not objects.** The masks are not clean, as the program itself warns, and counting sweets would take the morphology of chapter 11 and the connected components of [10_02](#10_02). The brown balls are in no mask: their value is below the minimum.

### How it works

The image is converted to HSV with `cv::cvtColor` and `cv::COLOR_BGR2HSV`, as in 03_02. In 8 bits the hue goes from 0 to 179 (degrees divided by 2), with approximate centers at 0 and 180 (red), 30 (yellow), 60 (green), 90 (cyan), 120 (blue) and 150 (magenta). Each color is selected with a box in HSV:

```cpp
void cv::inRange(cv::InputArray src, cv::InputArray lowerb,
                 cv::InputArray upperb, cv::OutputArray dst);
```

- `src`: the image in HSV.
- `lowerb`, `upperb`: the two ends of the range, both included, one value per channel. The mask is 255 only where every channel falls inside, so the operation defines a box in color space. Here the hue takes a narrow interval, and saturation and value a wide one shared by all colors, S in [120, 255] and V in [120, 255]. Those minimums leave out the near-gray and the dark pixels, whose hue is noise.
- `dst`: a single-channel `CV_8U` mask, ready to be used with `cv::bitwise_and` to cut out the original image.

```cpp
cv::inRange(hsv, cv::Scalar(range.hue_min, 120, 120),
                 cv::Scalar(range.hue_max, 255, 255), mask);
```

The cut-out is `cv::bitwise_and(src, src, segmented, mask)`, the *and* of the image with itself limited by the mask (04_03), and the percentage comes from `cv::countNonZero(mask)` divided by the number of pixels. For red, the example calls `cv::inRange` twice, with [0, 2] and [172, 179], and joins the two masks with `cv::bitwise_or`.

### Things to try

1. Compute the hue histogram of the pixels with S ≥ 120 and V ≥ 120 (`cv::calcHist` with a mask, as in chapter 5). Where are its peaks? Do they match the ranges of the example?
2. Widen red to [0, 10] and [170, 179]. How much does its percentage grow, and which balls do the new pixels come from?
3. Lower `Config::MIN_VALUE` to 0. What gets into the masks that did not before?
4. Do the same segmentation in BGR, with a box around the color of a blue sweet. Does it stand up to shadows and highlights as well as in HSV?

---

[Guide index](README.md) · [Versión en español](../es/10_region_segmentation.md)
