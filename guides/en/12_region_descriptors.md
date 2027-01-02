# Chapter 12 · Region descriptors

[Versión en español](../es/12_region_descriptors.md) · [Guide index](README.md)

Guide to the examples of chapter 12 of the book. Each section covers one example of the [`12_region_descriptors`](../../12_region_descriptors/) folder: what it does, how to run it, what output to expect, how it works and what to try next. The commands are written from the root of the repository, with the examples already configured as the [installation guide](installation.md) explains.

| Example | What it does | Book section |
|---------|--------------|--------------|
| [12_01](#12_01) | Computes the convex hull, the solidity and the convexity defects of a silhouette | *Convex hull and solidity* |
| [12_02](#12_02) | Measures the perimeter, circularity, elongation, orientation and Euler number of five pieces | *Topological properties*, *Metric properties* |
| [12_03](#12_03) | Describes three textures with their histogram, their co-occurrence matrix and their local binary patterns | *Texture* |
| [12_04](#12_04) | Binarizes some coins with Otsu and computes the moments of each one, its centroid, area and perimeter | *Moments and Hu invariants* |
| [12_05](#12_05) | Checks the invariance of the seven Hu moments and compares four shapes with `cv::matchShapes` | *Moments and Hu invariants* |

<a id="12_01"></a>
## 12_01 · Convex hull and defects

Code: [`12_01_convex_hull`](../../12_region_descriptors/12_01_convex_hull/main.cpp)

Binarizes the silhouette of a horse with Otsu, takes its largest external contour, computes its convex hull and its solidity, and finds the convexity defects, keeping only those deeper than a minimum. The horse is strongly non-convex because of the legs, the neck and the tail.

### Build and run

```bash
cmake --build vision_examples/build --target 12_01_convex_hull   # or: make, in the example folder
cd vision_examples/bin
./12_01_convex_hull                        # horse.png, minimum depth of 10 pixels
./12_01_convex_hull --depth=5              # another minimum depth
./12_01_convex_hull my_silhouette.png      # a light region on a dark background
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

<a id="12_02"></a>
## 12_02 · Shape properties

Code: [`12_02_shape_properties`](../../12_region_descriptors/12_02_shape_properties/main.cpp)

Draws five pieces (a disk, a washer with the same outer edge, the same ellipse at 25° and at 115°, and a plate with two holes) and measures in each one the metric and topological properties of the book: pixels, perimeter, circularity, elongation, orientation, holes and Euler number. Almost everything is computed from the definition, to see what each property tells apart and what it misses.

### Build and run

```bash
cmake --build vision_examples/build --target 12_02_shape_properties   # or: make, in the example folder
cd vision_examples/bin
./12_02_shape_properties          # reads no file
```

One window opens, *Shape properties*, with the five pieces, the centroid of each one in yellow and the axes of its equivalent ellipse, the major one in red and the minor one in green. Any key closes it.

### What to look at

```
              pixels  perimeter  circularity  elongation  orientation  holes  Euler
  disk         26565      609.5        0.890        1.00            -      0      1
  washer       21540      609.5        0.890        1.00            -      1      0
  ellipse 25   24343      781.0        0.495        3.75         25.0      0      1
  ellipse 115  24337      781.0        0.495        3.75        115.0      0      1
  plate        30269      780.0        0.698        1.88          0.0      2     -1

Press any key to exit...
```

- **The outer edge does not tell the disk from the washer.** They have the same perimeter, 609.5, and the same circularity, 0.890, because their outer contour is the same. The number of pixels and the Euler number separate them, and the second one does it with an integer that does not depend on the size.
- **The circularity of a disk does not reach 1.** The perimeter of a chain of pixels comes out a bit more than 5% above the real one, and a larger radius does not fix it. A circularity of 0.89 is what a perfect circle gives on a grid.
- **Turning the ellipse only changes its orientation.** The perimeter, the circularity and the elongation are the same at 25° and at 115°, and the pixels differ by 6 out of 24,000, because of the grid. The elongation is 3.75 and not 170/45 = 3.78 because the region includes the whole pixels of the edge, which adds half a pixel to each semiaxis.
- **The angle grows clockwise.** In an image y points down, so the 25° axis goes down to the right. With y pointing up, the same axis would be at 155°.
- **The disk and the washer have no orientation.** Their two axes measure the same, and the angle the formula would give means nothing. The program prints a dash if the elongation is below 1.2.
- **The plate has two holes and E = −1.** One component minus two holes. Its axes stick out of the edge: they are those of the ellipse with the same second-order moments, not those of the rectangle.

### How it works

`measureAxes` goes through the mask once and accumulates the sums of the book: the number of pixels, Σx, Σy, Σx², Σy² and Σxy. They give the centroid and, subtracting the part due to the position, the three central moments M<sub>xx</sub>, M<sub>yy</sub> and M<sub>xy</sub>, which form the inertia matrix. The axes are 4·√(λ/A), with λ each of its two eigenvalues and A the number of pixels, the elongation is their ratio, and the orientation is that of the eigenvector of the larger one:

```cpp
piece.orientation = 0.5 * std::atan2(2.0 * mxy, mxx - myy) * 180.0 / CV_PI;
```

`std::atan2` returns an angle between −180° and 180°, half of it lies between −90° and 90°, and 180° is added to the negative ones, because an axis has no direction and both angles are the same. `cv::moments` gives those same sums in one call: it is what [12_04](#12_04) uses.

`measureContours` gets the rest from the contours:

```cpp
void cv::findContours(cv::InputArray image, cv::OutputArrayOfArrays contours,
                      cv::OutputArray hierarchy, int mode, int method,
                      cv::Point offset = cv::Point());
```

- `mode`: with `cv::RETR_CCOMP`, the contours are arranged in two levels, the outer ones of each component and those of its holes. Counting each level gives the two terms of the Euler number, E = CC − H.
- `hierarchy`: one `cv::Vec4i` per contour. Its fourth component is the index of the contour that encloses it, or −1 if there is none, and it tells whether the contour is outer or belongs to a hole.
- `method`: with `cv::CHAIN_APPROX_NONE` all the points of the contour are kept.

The function takes the object with 8 neighbors and the background with 4, one of the two consistent pairs. With the opposite one, a piece joined only by a corner would count as two.

The perimeter is `cv::arcLength` of the outer contour, and the circularity, 4π·area/P² with the area of `cv::contourArea`. That area is the one of the polygon through the centers of the edge pixels, and it does not see the holes: that is why the disk and the washer give the same. With the number of pixels they would give different values.

### Things to try

1. Compute the circularity with `piece.pixels` instead of `cv::contourArea`. Which pieces change the most, and why?
2. Cut the washer with a black line from the center to the edge (`cv::line`, 9 pixels thick). What happens to the holes, the Euler number and the circularity?
3. Set `MIN_ELONGATION` to 0 and draw the first ellipse with semiaxes 48 and 45. Does it recover the 25°? Which orientation comes out for the disk, and what does it mean?
4. Add a second piece to one of the masks. What Euler number comes out? Which properties stop making sense, and what should be done before measuring?

<a id="12_03"></a>
## 12_03 · Texture

Code: [`12_03_texture`](../../12_region_descriptors/12_03_texture/main.cpp)

Describes three textures (sky, facade and aerial view) in three ways: with the statistics of their histogram, with the co-occurrence matrix (GLCM) and with the histogram of local binary patterns (LBP). They are the same 256 × 256 crops the book uses, and they show what each descriptor tells apart and what it misses. The main modules of OpenCV have neither the GLCM nor the LBP, so the example writes both.

### Build and run

```bash
cmake --build vision_examples/build --target 12_03_texture   # or: make, in the example folder
cd vision_examples/bin
./12_03_texture                       # neighbor 1 pixel away
./12_03_texture --distance=16         # neighbor 16 pixels away
./12_03_texture my_texture.png        # adds the center of your image as a fourth texture
```

Three windows open: *Textures*, with the crops; *Co-occurrence matrices*, with the matrix of each one in false color and logarithmic scale; and *LBP codes and histograms*, with the code of every pixel as a gray level and, below, the histogram of the codes. Any key closes them. Aerial view: derived from PNOA 2023, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) scne.es.

### What to look at

```
First-order statistics (from the histogram)
                  mean   sigma   entropy
  sky             88.5     6.0      4.32
  facade         107.5    47.4      7.47
  aerial view    104.3    47.1      7.43

Co-occurrence matrix, neighbor 1 px to the right (32 levels)
                energy  contrast  homogeneity  correlation  entropy
  sky           0.3690       0.1        0.958        0.934     1.96
  facade        0.0124       9.1        0.486        0.871     7.72
  aerial view   0.0083       9.1        0.499        0.869     7.62

Correlation against the distance of the neighbor
  distance           1       2       4       8      16      32
  sky            0.934   0.914   0.877   0.800   0.696   0.563
  facade         0.871   0.716   0.656   0.581   0.481   0.419
  aerial view    0.869   0.705   0.531   0.379   0.237   0.174

Chi-square distance between LBP histograms (0 = same texture)
  sky - facade              0.210
  sky - aerial view         0.206
  facade - aerial view      0.041

Press any key to exit...
```

- **The histogram does not tell the facade from the aerial view.** They have almost the same mean, deviation and entropy, although to the eye they look nothing alike. The sky does stand apart: it has hardly any contrast.
- **Neither does the GLCM at one pixel.** The contrast is 9.1 in both: from one pixel to the next they are equally rough. In the window, the two matrices spread around the diagonal, while that of the sky stays in a few cells next to it, because its neighbors almost always have equal levels.
- **Distance is what separates them.** At 16 pixels the correlation of the facade is 0.481 and that of the aerial view 0.237, half as much. The facade keeps structure at that scale, because its elements repeat. The offset is the question put to the texture.
- **The LBP separates them without choosing a distance**, though not by much: 0.041, against the 0.21 that separates them from the sky.

### How it works

```cpp
cv::Mat cooccurrence(const cv::Mat & gray, const cv::Point & offset);
Haralick describe(const cv::Mat & glcm);
cv::Mat localBinaryPatterns(const cv::Mat & gray);
double chiSquare(const cv::Mat & a, const cv::Mat & b);
```

- `cooccurrence` reduces the image from 256 to 32 levels and goes through the pixels. For each one it takes the level `i` of the pixel and the level `j` of the neighbor at `offset`, and adds one to cell (i, j) and another to (j, i): that makes the matrix symmetric, and counting to the right is the same as counting to the left. At the end it divides by the total, and every cell becomes a probability. With all 256 levels the matrix would have 65 536 cells for about as many pairs, and would come out almost empty.
- `describe` sums the matrix up in the descriptors of the book. Contrast weighs each cell by its squared distance to the diagonal, and homogeneity does the opposite. Correlation says how much is known about the neighbor from knowing the pixel.
- `localBinaryPatterns` compares each pixel with its eight neighbors and writes a 1 for every neighbor greater than or equal to it. The eight bits, clockwise from the top-left corner, form a code from 0 to 255. As it only uses comparisons, making the image lighter or darker does not change the codes as long as the order of the levels is kept.
- `chiSquare` compares two histograms of codes and goes from 0 (equal) to 1 (no code in common). It is the symmetric version: `cv::compareHist` with `cv::HISTCMP_CHISQR` divides by the first histogram only, and gives another value if they are swapped ([05_02](05_histogram.md#05_02)).

### Things to try

1. Run it with `--distance=16` and compare the matrices with those at one pixel. Where does the mass of each one move?
2. Change `cv::Point(distance, 0)` to `cv::Point(0, distance)` to look vertically. Which texture changes the most? What does it have that the others do not?
3. Take a photo of a wall, a fabric or a floor and give it to the program. Which of the three is it closest to according to the LBP? And according to the contrast?
4. Add 40 to one of the crops before computing its LBP (`t.gray + 40`). Does the histogram of codes change? Repeat it multiplying by 0.5: why does it change now, if the order should be kept?
5. Raise `Config::LEVELS` to 256 and lower it to 8. Which descriptors move just because the number of levels changes? Can matrices with different quantizations be compared?

<a id="12_04"></a>
## 12_04 · Moments of a region

Code: [`12_04_region_moments`](../../12_region_descriptors/12_04_region_moments/main.cpp)

Converts the coins image to gray, smooths it, binarizes it with Otsu's threshold and finds the outer contour of each region. It discards those enclosing 150 pixels or fewer and computes, for each of the rest, the spatial, central and normalized central moments, the centroid, the area and the perimeter.

### Build and run

```bash
cmake --build vision_examples/build --target 12_04_region_moments   # or: make, in the example folder
cd vision_examples/bin
./12_04_region_moments                   # coins.png
./12_04_region_moments my_photo.jpg      # any image, converted to gray
```

Six windows open: the original, the gray image, the smoothed one, the binary one (*Binary (Otsu)*), each contour filled with a color (*Colored Contours*) and the original with the contours in green, the centroids in red and their coordinates (*Contours with Centroids*). Images larger than 800 pixels on a side are reduced for display, but everything is computed at full resolution. Any key closes them.

### What to look at

Only the first of the three detailed contours is reproduced, plus a few rows of the final summary.

```
Image loaded: 1448x1086 pixels

Total contours found: 8
Contours after filtering (area > 150): 8

========================================
Detailed Moments Information
========================================

Contour #0:
  Centroid: (867.97, 770.56)
  Spatial moments:
    m00 = 24558.50, m10 = 21316136.33, m01 = 18923764.83
    m20 = 18549667321.25, m11 = 16425877329.71, m02 = 14630051969.42
    m30 = 16183630504709.20, m21 = 14294552498869.23, m12 = 12699346652632.73, m03 = 11347564570074.45
  Central moments:
    mu20 = 47817933.82, mu11 = 543896.18, mu02 = 48181111.37
    mu30 = -5497107.71, mu21 = 1542816.98, mu12 = 5590650.24, mu03 = -1405481.48
  Normalized central moments:
    nu20 = 7.93e-02, nu11 = 9.02e-04, nu02 = 7.99e-02
    nu30 = -5.82e-05, nu21 = 1.63e-05, nu12 = 5.92e-05, nu03 = -1.49e-05
...
(Showing only first 3 of 8 contours)

========================================
Area and Perimeter Summary
========================================
Contour # 0 | Area (m00): 24558.50 | Area (cv): 24558.50 | Perimeter:   585.91
Contour # 1 | Area (m00): 40794.00 | Area (cv): 40794.00 | Perimeter:   755.35
...
Contour # 6 | Area (m00): 45757.50 | Area (cv): 45757.50 | Perimeter:   798.57
Contour # 7 | Area (m00): 18486.50 | Area (cv): 18486.50 | Perimeter:   508.32
========================================
```

- **Eight contours for eight coins.** The moments describe a region, so the contour has to come from a segmentation. `cv::RETR_EXTERNAL` returns only the outer boundary of each region, and the holes that the relief leaves in the binary image do not count. In [08_04](08_edge_detection.md#08_04), which starts from the Canny edges, the same image gives 549.
- **`m00` and `cv::contourArea` agree on all eight.** On a contour, `cv::moments` does not count pixels: it computes the moments of the polygon formed by its points, the same one `cv::contourArea` measures. Hence areas such as 24558.50, which no pixel count can give: a polygon with integer vertices has an area that is a multiple of 0.5.
- **The normalized moments do not depend on the size.** The three detailed coins have areas of 24,559, 40,794 and 27,200 pixels, and all three give `nu20 + nu02` = 0.159. It is the value of a circle, 1/(2π), and the smallest possible: any other shape is more spread out for the same area. Among the central moments, `mu20` almost triples from one coin to another.

### How it works

After converting to gray and a 5 × 5 Gaussian blur (with σ derived from the size), the image is binarized with Otsu as in [10_02](10_region_segmentation.md#10_02), inverted because the coins are the dark part. The contours come from `cv::findContours` with `cv::RETR_EXTERNAL` and `cv::CHAIN_APPROX_SIMPLE`, and those with an area above 150 are kept. The moments of each one come from a single call:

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

1. Run it on `../../data/coins_overlap.png`. How many contours come out, and what is `nu20 + nu02` for one that joins two coins?
2. Fill each contour into a mask (`cv::drawContours` with `cv::FILLED`) and compare `cv::countNonZero` with `cv::contourArea`. Which one gives more, and why?
3. Change `cv::RETR_EXTERNAL` to `cv::RETR_LIST`. How many contours come out before and after the filter, and what do the new ones surround?
4. Compute `cv::moments` on the gray image with `binaryImage` set to `true` and to `false`. Which moments change, and in what proportion?

<a id="12_05"></a>
## 12_05 · Hu invariants

Code: [`12_05_hu_moments`](../../12_region_descriptors/12_05_hu_moments/main.cpp)

Runs two checks. First it computes the seven Hu invariants of the whole shapes image, taking the intensity of each pixel as mass, and those of the same image rotated 90° and reduced to 25 %, and compares the two sets. Then it extracts the contours of the four shapes, computes the invariants of each one and compares every pair with `cv::matchShapes`.

### Build and run

```bash
cmake --build vision_examples/build --target 12_05_hu_moments   # or: make, in the example folder
cd vision_examples/bin
./12_05_hu_moments                    # shapes.png
./12_05_hu_moments my_image.png       # any image, converted to gray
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
    h1 = 7.598126e-03  (log: 2.1193)
    ...
  Comparison (log-scale difference):
    h1: orig=2.1193  trans=2.1199  |diff|=0.0006  ✓ similar
    h2: orig=5.4954  trans=5.4887  |diff|=0.0067  ✓ similar
    h3: orig=7.9741  trans=7.9876  |diff|=0.0135  ✓ similar
    h4: orig=8.5019  trans=8.5255  |diff|=0.0237  ✓ similar
    h5: orig=-16.7609  trans=-16.7945  |diff|=0.0336  ✓ similar
    h6: orig=-11.2537  trans=-11.2722  |diff|=0.0186  ✓ similar
    h7: orig=-17.2571  trans=-17.4098  |diff|=0.1526  ✓ similar

Image similarity (cv::matchShapes):     0.000125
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

From their centroids and the image, contour 0 is the triangle, 1 the square rotated 45° (a diamond), 2 the circle and 3 the square.

- **The rotated and reduced image keeps the seven invariants**: the largest difference on the logarithmic scale is that of `h7`, 0.15, and `cv::matchShapes` between the two images gives 0.000125. The differences come from the edges, which the reduction to a quarter samples again.
- **The mass is the shapes.** The original image is a white canvas with four black shapes, and without inverting it the moments would describe the canvas. Since each pixel of the shapes weighs 255, `h1` comes out 255 times smaller than on a mask of zeros and ones: the numerator of η₂₀ grows with the intensity and the denominator with its square.
- **The diamond and the square are the same shape for `cv::matchShapes`**: their distance is 0.000412, against about 0.03 between either of them and the circle and more than 0.11 with the triangle. The matrix is symmetric, with zeros on the diagonal.
- **An invariant that should be zero gives a meaningless logarithm.** The diamond is symmetric, and its third-order invariants should vanish, like those of the book's rectangle. Out come values such as `-1.514826e-53`, rounding leftovers, whose logarithm is -52.8196. Their sign and size say nothing about the shape. The same holds for the `h7` of the triangle, `5.070675e-25`.

### How it works

The first part works on the gray image inverted with `cv::bitwise_not`, without binarizing it. `cv::moments(mass, false)` takes the intensity of each pixel as mass, and the rotated version comes from `cv::getRotationMatrix2D` (90° about the center, scale 1) and `cv::warpAffine` with the same size, followed by `cv::resize` with a factor of 0.25. Since the image is square, the 90° rotation leaves nothing out. The invariants come from the moments with:

```cpp
void cv::HuMoments(const cv::Moments & m, double hu[7]);
```

- `m`: the moments of the region, as `cv::moments` returns them.
- `hu`: receives the seven invariants, in order, from φ₁ to φ₇ (`h1` to `h7` in the output).

Their magnitudes are very uneven (in this output, from `1.9e-01` to `1.5e-53`), so the program also prints them as `-sign(h)·log10|h|`, the scale of the book's table, and writes 0 when the invariant is exactly zero. The `✓ similar` mark appears when the difference is below 0.5, a threshold chosen by the program.

The second part smooths the image, applies Canny with thresholds 50 and 150 and finds the external contours (`cv::RETR_EXTERNAL`), keeping those with an area above 500. Canny is enough here because the shapes are solid: the edge of each one closes, and `cv::RETR_EXTERNAL` keeps its outer side. In a real image the edges break, and the object has to be segmented first, as in [12_04](#12_04). Each pair is compared with:

```cpp
double cv::matchShapes(cv::InputArray contour1, cv::InputArray contour2,
                       int method, double parameter);
```

- `contour1`, `contour2`: the two contours being compared. It also accepts gray images, and the first part of the example uses it that way.
- `method`: `cv::CONTOURS_MATCH_I1`, `I2` or `I3`, the three ways of combining the differences between the seven invariants on a logarithmic scale. The example uses `I1`, which adds up the absolute differences between their inverses.
- `parameter`: not used by the current implementation, so 0 is passed.
- The returned value is a **distance**: 0 means identical shapes, and the larger it is, the more different they are. It has no upper bound.

### Things to try

1. Remove the inversion (`cv::bitwise_not`), so that the mass is the white canvas and not the shapes. Are the differences still small? What shape do the invariants describe now?
2. Pass `true` as the second argument in the two calls to `cv::moments`, the one of the original image and the one of the transformed image. Which invariants change, and why?
3. Change `ROTATION_ANGLE` to 45. Is any shape cut by the edge of the canvas, and how does it affect the comparison?
4. Change `cv::CONTOURS_MATCH_I1` to `I2` and to `I3`. Is the diamond still the shape closest to the square? Does the order of the others change? And is the matrix still symmetric with both?
5. Crop from `../../data/test_chart.png`, the book's test chart, the tile of canonical shapes (row 3, column 1: x from 0 to 255, y from 512 to 767), which holds a circle, a rotated square, a triangle and a star, and give it to the example. Which pair of shapes gives the lowest `cv::matchShapes` value, and did you expect it?

---

[Guide index](README.md) · [Versión en español](../es/12_region_descriptors.md)
