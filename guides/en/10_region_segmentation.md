# Chapter 10 · Region segmentation

[Versión en español](../es/10_region_segmentation.md) · [Guide index](README.md)

Guide to the examples of chapter 10 of the book. Each section covers one example of the [`10_region_segmentation`](../../10_region_segmentation/) folder: what it does, how to run it, what output to expect, how it works and what to try next. The commands are written from the root of the repository, with the examples already configured as the [installation guide](installation.md) explains.

| Example | What it does | Book section |
|---------|--------------|--------------|
| [10_01](#10_01) | Compares a fixed threshold, those of Otsu, Ridler-Calvard, the triangle method and the Gaussian Bayes classifier, and an adaptive one on the same image | *Thresholding* |
| [10_02](#10_02) | Binarizes with Otsu, labels the connected components and discards the noise by area | *Connected component labeling* |
| [10_03](#10_03) | Grows a region from the point under the mouse with one click, comparing with the seed or with the neighbor | *Region growing* |
| [10_04](#10_04) | Splits the image into homogeneous blocks with a quadtree and merges the neighbors that look alike, with two criteria | *Split and merge* |
| [10_05](#10_05) | Segments colors by hue with `cv::inRange`, using two ranges for red | *Color segmentation* |

<a id="10_01"></a>
## 10_01 · Thresholding

Code: [`10_01_threshold`](../../10_region_segmentation/10_01_threshold/main.cpp)

Converts an image to gray and thresholds it ten ways: the five fixed threshold types of `cv::threshold` with T = 127, the two automatic thresholds of OpenCV (Otsu and the triangle method), those of Ridler-Calvard and the Gaussian Bayes classifier, which OpenCV does not include and the example programs, and the Gaussian adaptive threshold. It shows the results together in a grid, each panel with the threshold it used.

### Build and run

```bash
cmake --build vision_examples/build --target 10_01_threshold   # or: make, in the example folder
cd vision_examples/bin
./10_01_threshold                  # coins.png
./10_01_threshold my_photo.jpg     # any image, converted to gray
```

A single window opens, *Threshold Methods Comparison (global + adaptive)*, with a grid of 3 × 4 panels. The first row holds the original, BINARY, BINARY_INV and TRUNC. The second, TOZERO, TOZERO_INV, TRIANGLE and the adaptive result. The third gathers the three methods that separate two classes, OTSU, RIDLER and BAYES, next to the histogram they work on, with the thresholds of Otsu and Bayes marked. Any key closes it.

### What to look at

```
Ridler-Calvard, from the mean: 208.79 -> 175.92 -> 171.82 -> 171.57 -> 171.57
Otsu: 171, Ridler-Calvard: 171.57, pixels that change: 0
Bayes, a normal for each class of Otsu:
  dark   (f <= 171): P = 0.1640, mean = 116.19, sigma = 25.50
  bright (f >  171): P = 0.8360, mean = 226.95, sigma =  6.38
  roots: 200.64 and 268.06
Otsu: 171, Bayes: 200.64, pixels that change: 20550
Dark part of the image: 16.4 % with Otsu, 17.7 % with Bayes
```

The label of each panel carries the threshold used, `T=127` in the five fixed ones and the computed one in the automatic ones. With `coins.png` they are `OTSU (T=171)`, `RIDLER (T=171)`, `BAYES (T=200)` and `TRIANGLE (T=218)`. The label only shows the integer part.

- **Ridler-Calvard and Otsu get to the same place by different routes.** Otsu tries the 256 thresholds and keeps the one that best separates the two classes. Ridler-Calvard starts from the mean of the image and jumps to the midpoint between the means of the two classes until it stops moving: here four steps are enough. The threshold is 171.57 and not 171, but the levels are integers, so no pixel changes sides.
- **Bayes raises the threshold by 30 levels, from 171 to 200.64.** The reason is that the two classes are spread very differently: the background is very compact (σ = 6.38) and the coins, very scattered (σ = 25.50). A pixel of level 190 is almost six deviations away from the mean of the background and less than three from that of the coins, so it most likely belongs to a coin, even though its level is closer to the background. Otsu does not look at the spread and takes it as background. The 20,550 pixels that change are mostly the shadow at the edge of the coins and part of the engraving.
- **The histogram explains the thresholds at a glance.** The curves are the two fitted normals, and the threshold of Bayes is where they cross. The vertical axis is logarithmic, because in a linear one the peak of the background would flatten everything else, and that is why the normals look like parabolas. They do not match the data completely either: that each class is normal is an assumption of the method.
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

The threshold of Ridler and Calvard is computed by `ridlerCalvard` on the histogram (`cv::calcHist`), and not on the pixels: each iteration is 256 sums, whatever the size of the image. In each one, the levels up to T form one class and those above it, the other, and the new T is the midpoint between their two means. It stops when T changes by less than 0.05.

The one of Bayes is computed by `bayesThreshold`, also on the histogram:

```cpp
BayesFit bayesThreshold(const cv::Mat & histogram, double split);
```

- `histogram`: the 256 levels, as `grayHistogram` returns them.
- `split`: the initial threshold, that of Otsu. The levels up to it form the dark class, and the rest, the bright one.
- Returns the two classes, the roots and the threshold. If there is no threshold, `problem` says why.

From each class it takes the share of pixels P and its normal p, with the mean μ and the variance σ² of its levels. The boundary is the level where both contribute the same, P₁·p₁(T) = P₂·p₂(T). Taking logarithms leaves the quadratic equation of the book, A·T² + B·T + C = 0. Of its two roots, the useful one is the one between the two means: here 200.64, because 268.06 is not even a gray level. There are three special cases:

- If the variances are equal, A = 0 and the equation is linear: T = −C/B.
- If a class is empty or has a single level, no normal can be fitted to it.
- If no root falls between the means, the normals do not cross there. It happens when one class is so small and scattered that the other one dominates at every level between the two means.

In the last two, the program says so, leaves the BAYES panel in black and goes on with the rest.

The thresholds are always applied to the full-size image. Each result is then reduced only once, with `cv::INTER_AREA`, so that the grid is no larger than 1600 × 900 pixels, and the label is written on the reduced panel: written before, it would shrink with it and be unreadable. The panels are joined with `cv::hconcat` (in a row) and `cv::vconcat` (one row on top of another).

### Things to try

1. Give `cv::adaptiveThreshold` a `blockSize` larger than a coin (for example, 301) and raise `C` to 10. Are the coins filled now? What happens to the dots in the background?
2. Replace `cv::ADAPTIVE_THRESH_GAUSSIAN_C` with `cv::ADAPTIVE_THRESH_MEAN_C`. Can you see any difference?
3. Make a version of `coins.png` with uneven lighting (multiply it by a left-to-right ramp) and run the example on it. Does any global threshold keep all the coins? And the adaptive one?
4. Run it on `../../data/building_facade.png`, whose histogram has no two clear modes. Which thresholds do Otsu, Ridler-Calvard and Bayes choose, what do they separate, and do the first two still agree?
5. The two classes of Bayes come from the threshold of Otsu. Call `bayesThreshold` again with its own result as `split`, and repeat it several times. Does the threshold settle? Where?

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
## 10_03 · Region growing with `cv::floodFill`

Code: [`10_03_flood_fill`](../../10_region_segmentation/10_03_flood_fill/main.cpp)

Grows a region from the point under the mouse and fills it with color. It is the region growing of the book, with the click as the seed: a pixel joins if it touches the region and looks enough like it. The two trackbars set the tolerance, and the keyboard chooses what each pixel is compared with (the seed or its neighbor) and the connectivity, to see how far the region reaches in each case. It is also the connected component labeling of [10_02](#10_02) reduced to a single region: `cv::floodFill` labels the one that contains the seed, and `cv::connectedComponents`, all of them.

### Build and run

```bash
cmake --build vision_examples/build --target 10_03_flood_fill   # or: make, in the example folder
cd vision_examples/bin
./10_03_flood_fill                  # fruits.jpg
./10_03_flood_fill my_photo.jpg     # any image, read in color
```

A window opens, *Flood Fill Demo*, with two trackbars, *Lower tolerance* and *Upper tolerance* (0 to 255, both at 20 at the start). A left click fills the region containing the point with a random color. The keys are:

| Key | Effect |
|-----|--------|
| `f` | Fixed range: each candidate is compared with the seed (initial mode) |
| `g` | Floating range: each candidate is compared with its already accepted neighbor |
| `s` | Simple: tolerance 0, only the exact color of the seed gets in |
| `4`, `8` | Connectivity (4 at the start) |
| `m` | Turns the mask on or off, shown in the *mask* window |
| `c` | Switches between color and gray, and restores the image |
| `r` | Restores the original image and clears the mask |
| `Esc` | Exits |

### What to look at

At start-up the program prints the help, and every click adds a line with the filled area. These are four, in fixed-range mode, with connectivity 4 and tolerances of 20:

```
=== Flood Fill Demo ===
Click on image to fill connected region with random color.

Keyboard controls:
  ESC  - Exit program
  c    - Toggle color/grayscale mode
  m    - Toggle mask visualization
  r    - Restore original image
  s    - Simple mode (exact color match)
  f    - Fixed range mode (compare to seed)
  g    - Floating range mode (compare to neighbors)
  4    - Use 4-connectivity
  8    - Use 8-connectivity

Filled 315 pixels at (256, 240)
Filled 1065 pixels at (100, 100)
Filled 19460 pixels at (400, 350)
Filled 7686 pixels at (50, 450)
```

- **The number is the value returned by `cv::floodFill`**, the area of the region in pixels. It is the way to measure, without looking, how much the fill changes when you touch the tolerance or the connectivity.
- **Fixed range versus floating range.** With a fixed range, everything that gets in resembles the seed, and the fill stops as soon as the image drifts away from it. With a floating range, each pixel is compared with its already accepted neighbor, so the front can travel along a whole gradient and end in a color that looks nothing like the starting one. That is the drift of the book: it is more expressive and, for the same reason, it leaks easily.
- **With the mask on (`m`), fills block each other.** What one click fills is off limits for the next ones: a second fill stops at the border of the first, and a click on an already filled area fills nothing. In the *mask* window, the latest fill is white and the previous ones gray.

### How it works

```cpp
int cv::floodFill(cv::InputOutputArray image, cv::InputOutputArray mask,
                  cv::Point seedPoint, cv::Scalar newVal,
                  cv::Rect * rect = 0,
                  cv::Scalar loDiff = cv::Scalar(),
                  cv::Scalar upDiff = cv::Scalar(),
                  int flags = 4);
```

- `image`: modified **in place**. The example keeps a separate copy so that it can restore it with `r`.
- `mask`: must be of type `CV_8U` and have **two more pixels** in each dimension. That extra frame acts as a wall for the algorithm, which then does not have to check the image bounds at every step. The non-zero pixels of the mask **block** the expansion, so the mask is also the way to confine the fill to an area. Without the `m` key, the example uses the other version of the function, the one without a mask.
- `seedPoint`, `newVal`: the seed and the fill color. The seed is the clicked point: `cv::setMouseCallback` tells OpenCV which function to call on every mouse event, and that function, `onMouse`, only attends to the press of the left button. In gray mode, the random color is converted to luminance with 0.299 R + 0.587 G + 0.114 B.
- `rect`: if given, returns the bounding box of the filled region.
- `loDiff`, `upDiff`: how much a candidate pixel may differ to join the region, below and above. They come from the two trackbars, and in simple mode they are 0.
- `flags`: a packed field. The low bits hold the connectivity (4 or 8). Bits 8 to 15 hold the value written to the mask, hence the `mask_value << 8` in the code. On top of that, `cv::FLOODFILL_FIXED_RANGE` compares each candidate with the seed instead of with the already accepted neighbor, and `cv::FLOODFILL_MASK_ONLY` writes only to the mask and leaves the image untouched.
- It returns the **number of filled pixels**, the area of the region.

```cpp
int flags = app.connectivity + (app.mask_value << 8) +
  (app.fill_mode == 1 ? cv::FLOODFILL_FIXED_RANGE : 0);
```

With the mask on, before each call the example lowers whatever is already in it to 128 (`cv::threshold(app.mask, app.mask, 1, 128, cv::THRESH_BINARY)`) and writes the new fill at 255, so the mask window tells the latest fill apart from the earlier ones. 128 is still non-zero and still blocks: for a fill to cross another one, the mask must be cleared, with `r` or by turning it off and on again with `m`.

### Things to try

1. Click on the same point with `f` and with `g`, restoring with `r` in between. How much does the area change? Where does the floating mode leak?
2. Repeat a click with connectivity 4 and with 8. Is there a region where the difference is large? Where does the fill escape?
3. Turn the mask on with `m`, fill a region and click next to it. Where does the second fill stop?
4. Change the example to use `cv::FLOODFILL_MASK_ONLY` and count regions without painting the image. What would you have to do to label every region of the image this way, like `cv::connectedComponents`?

<a id="10_04"></a>
## 10_04 · Split and merge

Code: [`10_04_split_and_merge`](../../10_region_segmentation/10_04_split_and_merge/main.cpp)

Segments a crop of `coins.png` in two steps. First it splits: a block whose pixels are not all close to its mean is cut into four, and so on down to a minimum size. Then it merges the neighboring regions that look alike, with two different criteria to compare what each one does. OpenCV does not include this method, so the example programs all of it.

### Build and run

```bash
cmake --build vision_examples/build --target 10_04_split_and_merge   # or: make, in the example folder
cd vision_examples/bin
./10_04_split_and_merge                       # coins.png
./10_04_split_and_merge --split=40 --merge=15 # looser thresholds
./10_04_split_and_merge my_photo.jpg --min=8  # any image, with leaves of 8 × 8 at least
```

Options: `--split`, the largest distance from a pixel to the mean of its block (20); `--merge`, the largest difference between the means of two regions that are joined (8); and `--min`, the side of the smallest block, a power of two (4). The example takes the largest central square whose side is a power of two, up to 1024.

Four windows open: the crop (*1. Crop*), the leaves of the tree (*2. Split: leaves of the quadtree*) and the borders left by each criterion (*3. Merge with the same predicate* and *4. Merge by difference of means*). Any key closes them.

### What to look at

```
=== Split and merge ===
Crop of 1024x1024 pixels at (212, 31)

Split (threshold 20.0): 15985 leaves
     4 x 4     14056 blocks, 21.4 % of the crop
     8 x 8      1426 blocks,  8.7 % of the crop
    16 x 16      325 blocks,  7.9 % of the crop
    32 x 32      118 blocks, 11.5 % of the crop
    64 x 64       41 blocks, 16.0 % of the crop
   128 x 128      18 blocks, 28.1 % of the crop
   256 x 256       1 blocks,  6.2 % of the crop

Merge: 33657 pairs of neighboring leaves
  same predicate:             10146 regions in 4 passes, the largest one with 347344 pixels (33.1 %)
  difference of means:        4865 regions in 8 passes, the largest one with 745776 pixels (71.1 %)
```

- **The tree spends its leaves where there is detail.** 88 % of the leaves are 4 × 4 and cover a fifth of the crop, almost all of them on the coins and their edges. The background is solved with a few dozen large blocks.
- **Splitting alone cuts the background into squares**, because a block can only be cut in half. Fixing that is the job of the merge, which joins neighbors even if they hang from different branches of the tree.
- **With the same predicate, the background is left in several pieces** (window 3). Each merge widens the range of levels of the region, and there comes a point where a large region admits nobody else.
- **With the difference of means, the background is a single region** (window 4), 71 % of the crop. In exchange, the criterion chains: every step is small, but the two ends of a region can be very different.
- **With these thresholds, neither of them gives one region per coin.** The relief of the coins has a lot of contrast, and thousands of small regions are left inside them. Raising `--merge` joins them (proposal 2).

### How it works

- **`Region`** keeps what the criteria need to know about a region: the number of pixels, their sum, the minimum and the maximum. The mean and the largest distance from a pixel to it come from there, and the union of two regions is obtained without looking at the pixels again.
- **`split`** uses a stack instead of recursion. The four quadrants of every block that is not homogeneous go in (top left, top right, bottom left and bottom right), and the last one in is always the next one out. The leaves are numbered in the order they come out.
- **`neighbors`** walks the label image and writes down the pairs of leaves that touch, with no repetitions and sorted.
- **`mergeRegions`** goes through the list of pairs again and again until a pass joins nothing. The unions are kept in the *union-find* structure of two-pass labeling: each label points to another one of its region, and joining keeps the smaller one.

The result of the merge **depends on the order** in which the pairs are seen, because every union changes the mean and the range of the region. That is why the example fixes the order of the stack, of the numbering and of the pairs: another order would give a similar number of regions, but not the same one.

Two OpenCV functions measure each block:

```cpp
cv::Scalar cv::sum(cv::InputArray src);
void cv::minMaxLoc(cv::InputArray src, double * minVal, double * maxVal = 0,
                   cv::Point * minLoc = 0, cv::Point * maxLoc = 0,
                   cv::InputArray mask = cv::noArray());
```

- `src`: the block, a region of interest (`image(block)`), which does not copy the pixels.
- `minVal`, `maxVal`: the lowest and the highest level. The positions and the mask are not needed here.

### Things to try

1. Pass `--split=40` and then `--split=10`. How do the number of leaves and their distribution by size change?
2. Raise `--merge` from 8 to 110 little by little. With which value is there one region per coin, plus the background? And from which one do the coins join the background?
3. Pass `--min=1`. Is it worth going down to the pixel? Look at how many new leaves appear and how many regions are left after merging.
4. Go through the pairs in reverse order (`pairs.rbegin()`). How many regions come out with each criterion, and which of the two depends more on the order?

<a id="10_05"></a>
## 10_05 · Color segmentation

Code: [`10_05_color_segmentation`](../../10_region_segmentation/10_05_color_segmentation/main.cpp)

Converts an image to HSV and selects with `cv::inRange` the pixels of four colors: orange, green and blue with one hue interval each, and red with two, because it sits on the seam of the hue. For each color it shows the mask and the image cut out by it, and prints how much of the image it covers. The ranges are those of the figures of the chapter.

### Build and run

```bash
cmake --build vision_examples/build --target 10_05_color_segmentation   # or: make, in the example folder
cd vision_examples/bin
./10_05_color_segmentation                  # smarties.png
./10_05_color_segmentation my_photo.jpg     # any color image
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
- **The percentages count pixels, not objects.** The masks are not clean, as the program itself warns, and counting candies would take the morphology of chapter 11 and the connected components of [10_02](#10_02). The brown balls are in no mask: their value is below the minimum.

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
4. Do the same segmentation in BGR, with a box around the color of a blue candy. Does it stand up to shadows and highlights as well as in HSV?

---

[Guide index](README.md) · [Versión en español](../es/10_region_segmentation.md)
