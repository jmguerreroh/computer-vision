# Chapter 12 · Region descriptors

[Versión en español](../es/12_region_descriptors.md) · [Guide index](README.md)

Lab guide for chapter 12 of the book. Each section covers one example of the [`12_region_descriptors`](../../12_region_descriptors/) folder: what it does, how to run it, what output to expect, how it works and what to try next. The commands are written from the root of the repository, with the examples already configured as the [installation guide](installation.md) explains.

| Example | What it does | Book section |
|---------|--------------|--------------|
| [12_01](#12_01) | Extracts contours with Canny and computes their moments, centroid, area and perimeter | *Moments and Hu invariants* |
| [12_02](#12_02) | Checks the invariance of the seven Hu moments and compares four shapes with `cv::matchShapes` | *Moments and Hu invariants* |
| [12_03](#12_03) | Computes the convex hull, the solidity and the convexity defects of a silhouette | *Convex hull and solidity* |

<a id="12_01"></a>
## 12_01 · Moments of a region

Code: [`12_01_region_moments`](../../12_region_descriptors/12_01_region_moments/main.cpp)

Converts the coins image to gray, smooths it, extracts its edges with Canny and finds the contours. It discards those enclosing 150 pixels or fewer and computes, for each of the rest, the spatial, central and normalized central moments, the centroid, the area and the perimeter.

### Build and run

```bash
cmake --build vision_examples/build --target 12_01_region_moments   # or: make, in the example folder
cd vision_examples/bin
./12_01_region_moments                   # coins.png
./12_01_region_moments my_photo.jpg      # any image, converted to gray
```

Six windows open: the original, the gray image, the smoothed one, the Canny edges, each contour filled with a color (*Colored Contours*) and the original with the contours in green, the centroids in red and their coordinates (*Contours with Centroids*). Images larger than 800 pixels on a side are reduced for display, but everything is computed at full resolution. Any key closes them.

### What to look at

Only the first of the three detailed contours is reproduced, plus a few rows of the final summary.

```
Image loaded: 1448x1086 pixels

Total contours found: 549
Contours after filtering (area > 150): 49

========================================
Detailed Moments Information
========================================

Contour #0:
  Centroid: (867.05, 769.19)
  Spatial moments:
    m00 = 24182.50, m10 = 20967400.83, m01 = 18600859.83
    m20 = 18226297905.75, m11 = 16127736854.71, m02 = 14354068558.08
    m30 = 15883794773265.45, m21 = 14019235953389.15, m12 = 12445504693779.98, m03 = 11112543843272.95
  Central moments:
    mu20 = 46544046.32, mu11 = -111133.31, mu02 = 46532673.07
    mu30 = -1742760.40, mu21 = 875448.54, mu12 = 1759989.22, mu03 = -878980.29
  Normalized central moments:
    nu20 = 0.08, nu11 = -0.00, nu02 = 0.08
    nu30 = -0.00, nu21 = 0.00, nu12 = 0.00, nu03 = -0.00
...
(Showing only first 3 of 49 contours)

========================================
Area and Perimeter Summary
========================================
Contour # 0 | Area (m00): 24182.50 | Area (cv): 24182.50 | Perimeter:   583.91
Contour # 1 | Area (m00): 24035.50 | Area (cv): 24035.50 | Perimeter:   581.57
...
Contour # 6 | Area (m00):   186.50 | Area (cv):   186.50 | Perimeter:  1656.97
...
Contour #48 | Area (m00):   585.50 | Area (cv):   585.50 | Perimeter:   210.33
========================================
```

- **The contours are not the coins but their edges.** Canny leaves thin strokes that do not always close, and `cv::findContours` goes round each stroke along both sides. The outer edge of each coin does close and gives two almost identical contours, one for each side of the stroke: these are the 16 above 18,000 pixels. The other 33 go round strokes of the relief, and enclose between 169 and 1284 pixels with perimeters up to 2255. There are 49 contours for eight coins.
- **`m00` and `cv::contourArea` agree on all 49 contours.** On a contour, `cv::moments` does not count pixels: it computes the moments of the polygon formed by its points, the same one `cv::contourArea` measures. Hence areas such as 24182.50, which no pixel count can give: a polygon with integer vertices has an area that is a multiple of 0.5.
- **The normalized moments of a thin stroke are very large.** Contour 0 is a whole coin and gives `nu20 + nu02` of 0.16, the same as the `h1` of the filled circle of [12_02](#12_02). Contour 2, which the program details next, is a stroke of the relief and gives 1.05. Normalization divides by a power of the area, and a stroke has very little area for how spread out it is.

### How it works

The preprocessing is that of Chapter 8: gray, a 5 × 5 Gaussian blur (with σ derived from the size) and Canny with thresholds 50 and 100. The contours come from `cv::findContours` with `cv::RETR_TREE` (all of them, with their hierarchy) and `cv::CHAIN_APPROX_SIMPLE`, and those with an area above 150 are kept. The moments of each one come from a single call:

```cpp
cv::Moments cv::moments(cv::InputArray array, bool binaryImage = false);
```

- `array`: a contour (the list of points) or a single-channel image. With a contour, the moments are those of the polygon it encloses, computed from its vertices. With an image, each pixel adds its intensity, as in the book's definition. On the same region the two results need not agree: one measures a polygon and the other counts cells.
- `binaryImage`: only matters with an image. With `true`, every non-zero pixel weighs 1, so the moments do not depend on the intensity.
- The returned `cv::Moments` structure holds the three sets up to order 3: `m00`…`m03` (spatial), `mu20`…`mu03` (central, invariant to translation) and `nu20`…`nu03` (normalized, also invariant to scale).

The centroid is `(m10/m00, m01/m00)`, and the `calculateCentroid` function returns `(0, 0)` when `m00` is 0, to avoid dividing by zero. The area and the perimeter come from the same list of points:

```cpp
double cv::contourArea(cv::InputArray contour, bool oriented = false);
double cv::arcLength(cv::InputArray curve, bool closed);
```

- `oriented`, of `cv::contourArea`: with `true` it gives the signed area, whose sign tells the direction in which the contour is traversed. The example uses the default.
- `closed`, of `cv::arcLength`: if the curve is closed, the segment joining the last point to the first one also counts. The example passes `true`.

On a binary mask, the area is the count of pixels at 1, which `cv::countNonZero` gives. The example does not compute it, but it is the area of the book's definition.

### Things to try

1. Replace Canny with the inverted Otsu binarization of [10_02](10_region_segmentation.md#10_02) (`cv::threshold` with `cv::THRESH_BINARY_INV | cv::THRESH_OTSU`). How many contours pass the filter now, and do their areas look like those of the coins?
2. With those contours, fill each one into a mask (`cv::drawContours` with `cv::FILLED`) and compare `cv::countNonZero` with `cv::contourArea`. Which one gives more, and why?
3. Change `cv::RETR_TREE` to `cv::RETR_EXTERNAL`. How many contours are left after the filter?
4. Compute `cv::moments` on the gray image with `binaryImage` set to `true` and to `false`. Which moments change, and in what proportion?

<a id="12_02"></a>
## 12_02 · Hu invariants

Code: [`12_02_hu_moments`](../../12_region_descriptors/12_02_hu_moments/main.cpp)

Runs two checks. First it computes the seven Hu invariants of the whole shapes image, taking the intensity of each pixel as mass, and those of the same image rotated 90° and reduced to 25 %, and compares the two sets. Then it extracts the contours of the four shapes, computes the invariants of each one and compares every pair with `cv::matchShapes`.

### Build and run

```bash
cmake --build vision_examples/build --target 12_02_hu_moments   # or: make, in the example folder
cd vision_examples/bin
./12_02_hu_moments                    # shapes.png
./12_02_hu_moments my_image.png       # any image, converted to gray
```

Four windows open: the original, the rotated and reduced image (*Rotated + Resized (1/4)*), the Canny edges and the analysis (*Hu Moments - Shape Analysis*), with the contour of each shape in a color, its centroid in red and the label `#i h1=`, with the first invariant on a logarithmic scale. Any key closes them.

### What to look at

Only contours 0 and 1 are reproduced. The other two have the same format.

```
Image loaded: 750x750 pixels

========================================
Hu Moments: Original vs Rotated+Resized
(Rotated 90° + Resized to 25%)
========================================
  Original image:
    h1 = 7.072777e-04  (log: 3.1504)
    ...
  Comparison (log-scale difference):
    h1: orig=3.1504  trans=3.1505  |diff|=0.0001  ✓ similar
    h2: orig=10.3879  trans=10.3908  |diff|=0.0029  ✓ similar
    h3: orig=14.5757  trans=14.6264  |diff|=0.0507  ✓ similar
    h4: orig=13.7781  trans=13.7870  |diff|=0.0089  ✓ similar
    h5: orig=-27.9762  trans=-28.0078  |diff|=0.0316  ✓ similar
    h6: orig=18.9731  trans=18.9831  |diff|=0.0100  ✓ similar
    h7: orig=-28.4697  trans=-28.5936  |diff|=0.1239  ✓ similar

Image similarity (cv::matchShapes):     0.000009
Total contours found: 4
Contours after filtering (area > 500): 4

========================================
Hu Invariant Moments per Contour
========================================

Contour #0:
  Centroid: (200.00, 563.90)
  Area: 4429.00  Perimeter: 314.59
  Hu moments:
    h1 = 1.924373e-01  (log: 0.7157)
    h2 = 1.749375e-06  (log: 5.7571)
    h3 = 4.557117e-03  (log: 2.3413)
    h4 = 4.899668e-08  (log: 7.3098)
    h5 = -7.321416e-13  (log: -12.1354)
    h6 = -6.480494e-11  (log: -10.1884)
    h7 = 5.070675e-25  (log: 24.2949)

Contour #1:
  Centroid: (550.00, 550.00)
  Area: 10078.00  Perimeter: 398.32
  Hu moments:
    h1 = 1.666042e-01  (log: 0.7783)
    h2 = 0.000000e+00  (log: 0.0000)
    h3 = 8.315175e-28  (log: 27.0801)
    h4 = 6.510556e-27  (log: 26.1864)
    h5 = -1.514826e-53  (log: -52.8196)
    h6 = 0.000000e+00  (log: 0.0000)
    h7 = 0.000000e+00  (log: 0.0000)
...
========================================
Shape Similarity (cv::matchShapes)
========================================
Method: CONTOURS_MATCH_I1 (lower = more similar)

                     C#0         C#1         C#2         C#3
         C#0    0.000000    0.112384    0.144271    0.112796
         C#1    0.112384    0.000000    0.031886    0.000412
         C#2    0.144271    0.031886    0.000000    0.031475
         C#3    0.112796    0.000412    0.031475    0.000000
```

From their centroids and from [`tools/data/create_shapes.py`](../../tools/data/create_shapes.py), contour 0 is the triangle, 1 the square rotated 45° (a diamond), 2 the circle and 3 the square.

- **The rotated and reduced image keeps the seven invariants**: the largest difference on the logarithmic scale is that of h7, 0.12, and `cv::matchShapes` between the two images gives 0.000009. But look at what is being measured: the image is a white canvas with four black shapes, so with intensity as mass the moments mostly describe the canvas, not the shapes. And since each pixel weighs up to 255, h1 comes out 255 times smaller than on a mask of zeros and ones: the numerator of η20 grows with the intensity and the denominator with its square.
- **The diamond and the square are the same shape for `cv::matchShapes`**: their distance is 0.000412, against about 0.03 between either of them and the circle and more than 0.11 with the triangle. The matrix is symmetric, with zeros on the diagonal.
- **An invariant that should be zero gives a meaningless logarithm.** The diamond is symmetric, and its third-order invariants should vanish, like those of the book's rectangle. Out come values such as `-1.514826e-53`, rounding leftovers, whose logarithm is -52.8196. Their sign and size say nothing about the shape. The same holds for the h7 of the triangle, `5.070675e-25`.

### How it works

The first part works on the gray image, without binarizing it. `cv::moments(gray, false)` takes the intensity of each pixel as mass, and the rotated version comes from `cv::getRotationMatrix2D` (90° about the center, scale 1) and `cv::warpAffine` with the same size, followed by `cv::resize` with a factor of 0.25. Since the image is square, the 90° rotation leaves nothing out. The invariants come from the moments with:

```cpp
void cv::HuMoments(const cv::Moments & m, double hu[7]);
```

- `m`: the moments of the region, as `cv::moments` returns them.
- `hu`: receives the seven invariants, in order, from φ1 to φ7.

Their magnitudes are very uneven (in this output, from `1.9e-01` to `1.5e-53`), so the program also prints them as `-sign(h)·log10|h|`, the scale of the book's table, and writes 0 when the invariant is exactly zero. The `✓ similar` mark appears when the difference is below 0.5, a threshold chosen by the program.

The second part smooths the image, applies Canny with thresholds 50 and 150 and finds the external contours (`cv::RETR_EXTERNAL`), keeping those with an area above 500. Each pair is compared with:

```cpp
double cv::matchShapes(cv::InputArray contour1, cv::InputArray contour2,
                       int method, double parameter);
```

- `contour1`, `contour2`: the two contours being compared. It also accepts gray images, and the first part of the example uses it that way.
- `method`: `cv::CONTOURS_MATCH_I1`, `I2` or `I3`, the three ways of combining the differences between the seven invariants on a logarithmic scale. The example uses `I1`, which adds up the absolute differences between their inverses.
- `parameter`: not used by the current implementation, so 0 is passed.
- The returned value is a **distance**: 0 means identical shapes, and the larger it is, the more different they are. It has no upper bound.

### Things to try

1. Invert the gray image (`cv::bitwise_not`) before the first part, so that the mass is the shapes and not the canvas. Are the differences still as small?
2. Pass `true` as the second argument of `cv::moments(gray, ...)`. Which invariants change, and why?
3. Change `ROTATION_ANGLE` to 45. What happens to the corners of the canvas that `cv::warpAffine` leaves out, and how does it affect the comparison?
4. Change `cv::CONTOURS_MATCH_I1` to `I2` and to `I3`. Is the diamond still the shape closest to the square? Does the order of the others change?
5. Crop from `../../data/test_chart.png`, the book's test chart, the tile of canonical shapes (row 3, column 1: x from 0 to 255, y from 512 to 767), which holds a circle, a rotated square, a triangle and a star, and give it to the example. Which pair of shapes gives the lowest `cv::matchShapes` value, and did you expect it?

<a id="12_03"></a>
## 12_03 · Convex hull and defects

Code: [`12_03_convex_hull`](../../12_region_descriptors/12_03_convex_hull/main.cpp)

Binarizes the silhouette of a horse with Otsu, takes its largest external contour, computes its convex hull and its solidity, and finds the convexity defects, keeping only those deeper than a minimum. The horse is strongly non-convex because of the legs, the neck and the tail.

### Build and run

```bash
cmake --build vision_examples/build --target 12_03_convex_hull   # or: make, in the example folder
cd vision_examples/bin
./12_03_convex_hull                        # horse.png, minimum depth of 10 pixels
./12_03_convex_hull --depth=5              # another minimum depth
./12_03_convex_hull my_silhouette.png      # a light region on a dark background
```

One window opens, *Convex hull and convexity defects*, with the region in dark gray on black, the hull in red and, for each defect above the threshold, the orange lines joining its start and end to its deepest point, marked in green. Any key closes it.

### What to look at

```
Region
  contour points        1695
  area                  29059.50 px
  convex hull area      56919.00 px
  hull vertices         27
  perimeter             1893.41 px
  solidity              0.5105   (area / hull area)

Convexity defects deeper than 10.0 px
  depth   38.06 px   farthest point (188, 73)
  depth   77.80 px   farthest point (51, 82)
  depth  120.34 px   farthest point (111, 136)
  depth   53.52 px   farthest point (268, 58)

  4 defect(s) kept, 18 discarded as contour noise.
  The discarded ones are shallower than the threshold: most are the
  sub-pixel steps every digital contour has, the rest small dents
  that this threshold treats as noise (try --depth).
```

- **A solidity of 0.5105**: the horse lacks almost half of its hull, which rests on only 27 of the 1695 points of the contour.
- **Of 22 defects, the 10-pixel threshold keeps 4**, between 38 and 120 pixels deep. They are the inlets you can see in the window.
- **Not all the discarded ones are steps of the digital contour.** With `--depth=1`, 8 pass and 14 are discarded: the four new ones measure 3.35, 4.57, 7.71 and 8.00 pixels, and the last two lie together, at (292, 20) and (289, 15). Check in the window whether they are shape or noise before choosing the threshold.

### How it works

The image is read in gray and binarized with Otsu (`cv::THRESH_BINARY`), so the region has to be lighter than the background. `cv::findContours` with `cv::RETR_EXTERNAL` and `cv::CHAIN_APPROX_NONE` returns the external contours with all their points, and the example takes the one with the largest area: the rest would be specks. The hull comes from:

```cpp
void cv::convexHull(cv::InputArray points, cv::OutputArray hull,
                    bool clockwise = false, bool returnPoints = true);
```

- `points`: the contour, as `cv::findContours` returns it.
- `clockwise`: the direction in which the hull is traversed. The example uses the default.
- `returnPoints`: decides what comes out in `hull`. With `true` it is the **points** of the polygon, which is what is needed to measure its area and to draw it. With `false` it is the **indices** of those points within the contour, and that is the form `cv::convexityDefects` requires. The example calls it twice, once each way, because it needs both.

The solidity is the `cv::contourArea` of the contour divided by the `cv::contourArea` of the hull. The defects come from:

```cpp
void cv::convexityDefects(cv::InputArray contour, cv::InputArray convexhull,
                          cv::OutputArray convexityDefects);
```

- `contour`: the same contour.
- `convexhull`: the hull as indices, not as points.
- `convexityDefects`: one `cv::Vec4i` per defect, with the index of the start point, that of the end point, that of the point farthest from the hull and the **depth**. That fourth component comes in **fixed point with eight fractional bits**, so it has to be divided by 256 to read it in pixels. It is the classic mistake with this function, and it goes unnoticed because it breaks nothing: it simply makes every depth 256 times larger.

The example only calls it when the hull has more than three vertices, and discards the defects shallower than `--depth`.

### Things to try

1. Run it with `--depth=1`, `--depth=5` and `--depth=50`. Where would you put the boundary between shape and noise on this silhouette?
2. Run it on `../../data/shapes.png`, which has black shapes on a white background. Which region does it take as the largest, and what solidity does it give? What changes if you use `cv::THRESH_BINARY_INV`?
3. Remove the division by 256 and run it with the default threshold. How many defects pass now?
4. Change `cv::CHAIN_APPROX_NONE` to `cv::CHAIN_APPROX_SIMPLE`. Do the area, the solidity and the number of discarded defects change?

---

[Guide index](README.md) · [Versión en español](../es/12_region_descriptors.md)
