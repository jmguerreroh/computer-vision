# Chapter 8 · Edge detection

[Versión en español](../es/08_edge_detection.md) · [Guide index](README.md)

Guide to the examples of chapter 8 of the book. Each section covers one example of the [`08_edge_detection`](../../08_edge_detection/) folder: what it does, how to run it, what output to expect, how it works and what to try next. The commands are written from the root of the repository, with the examples already configured as the [installation guide](installation.md) explains.

| Example | What it does | Book section |
|---------|--------------|--------------|
| [08_01](#08_01) | Computes the Sobel gradient by hand with `cv::filter2D` and with `cv::Sobel`, and checks that they match | *Sobel operator* |
| [08_02](#08_02) | Applies Canny to the gray image with and without a previous Gaussian smoothing | *Canny detector* |
| [08_03](#08_03) | Computes the Laplacian by hand and with `cv::Laplacian`, takes the edges from its zero crossings and detects points and lines with masks | *Laplacian operator* and *Point and line detection* |
| [08_04](#08_04) | Extracts with `cv::findContours` the contours of a Canny map and counts how many come out | *Chain codes* |
| [08_05](#08_05) | Builds the Freeman code of each contour of a binary image and its first difference | *Chain codes* |

<a id="08_01"></a>
## 08_01 · Sobel operator

Code: [`08_01_sobel_edges`](../../08_edge_detection/08_01_sobel_edges/main.cpp)

Computes the gradient of a gray image in two ways: by hand, applying the two Sobel masks of the book with `cv::filter2D`, and with the optimized function `cv::Sobel`. It shows the two derivatives separately and their combination, and also the mixed derivative (`dx = 1, dy = 1`), which is not a detector of diagonal edges.

### Build and run

```bash
cmake --build vision_examples/build --target 08_01_sobel_edges   # or: make, in the example folder
cd vision_examples/bin
./08_01_sobel_edges                  # building_facade.png
./08_01_sobel_edges my_photo.jpg     # any image, read in gray
```

Eight windows open, reduced to fit on the screen (the computation runs at full resolution): the original, the three of the manual method (*Manual: Gradient X*, *Gradient Y* and *Combined Edges*) and the four of `cv::Sobel`, which add *Sobel: Mixed derivative d2/dxdy*. Any key closes them.

### What to look at

The console shows a single line, and the rest is in the windows:

```
Largest difference between the manual masks and cv::Sobel: 0 in x, 0 in y
```

- **Both ways give exactly the same result.** The largest difference between the two gradients is 0 in both directions, so the *Manual* and *Sobel* windows are identical, pixel by pixel. Behind `cv::Sobel` there is nothing other than a filter with the mask of the book, only a faster (separable) implementation.
- **Each derivative sees one orientation.** *Gradient X* shows only the vertical edges of the facade, such as the sides of the windows, and *Gradient Y* only the horizontal ones. The combination responds to both.
- **Bright-to-dark and dark-to-bright edges come out equally white.** The gradient has a sign, but `cv::convertScaleAbs` takes the absolute value before going back to 8 bits. It also saturates: in this image G<sub>x</sub> goes from −756 to 786, and everything above 255 looks equally white.
- **The mixed derivative is zero along horizontal and vertical edges, and responds at corners and along slanted edges.** That is why it is neither a corner detector nor a diagonal edge detector: it does not tell one from the other.

### How it works

The manual method defines the two masks as 3 × 3 matrices and applies them with `cv::filter2D` at depth `CV_16S`. The OpenCV function does the same in one call:

```cpp
void cv::Sobel(cv::InputArray src, cv::OutputArray dst, int ddepth,
               int dx, int dy, int ksize = 3, double scale = 1,
               double delta = 0, int borderType = cv::BORDER_DEFAULT);
```

- `ddepth`: depth of the output. It must be signed, `CV_16S` or `CV_32F`: the gradient is negative on edges that go from bright to dark, and with `CV_8U` that half would be lost when clipped to zero.
- `dx`, `dy`: order of the derivative along each axis. `dx = 1, dy = 0` gives G<sub>x</sub> and `dx = 0, dy = 1` gives G<sub>y</sub>. Setting both to zero makes no sense. With both at 1 you get the mixed derivative ∂²f/∂x∂y.
- `ksize`: side of the mask, odd. With 3 the matrices of the book are used, and with −1 (`cv::FILTER_SCHARR`) the Scharr kernel is applied, more accurate at that same size.
- `scale`, `delta`: factor and offset applied to the result, useful to bring it to a displayable range.

To see the gradient you have to go back to 8 bits:

```cpp
cv::convertScaleAbs(grad_x, abs_grad_x);      // |Gx|, saturated to [0, 255]
cv::addWeighted(abs_grad_x, 0.5, abs_grad_y, 0.5, 0, combined);
```

`cv::convertScaleAbs` takes the absolute value and saturates, so edges in both directions become bright. The magnitude is approximated with 0.5·|G<sub>x</sub>| + 0.5·|G<sub>y</sub>|, which is the scaled L1 norm: much faster than the square root and good enough for thresholding. The 0.5 weights keep the sum from exceeding 255. The approximation is not exact on the strongest edges: each absolute value saturates at 255 before the sum.

The comparison between the two methods uses the infinity norm of the difference, which is the largest absolute value:

```cpp
double cv::norm(cv::InputArray src1, cv::InputArray src2, int normType = cv::NORM_L2);
```

What is compared are the `CV_16S` gradients, with their sign and before `cv::convertScaleAbs`: the absolute value would make 300 and −300 equal, and the saturation, 300 and 700.

### Things to try

1. Replace `CV_16S` with `CV_8U` in the calls to `cv::Sobel` that compute G<sub>x</sub> and G<sub>y</sub>, and remove the line that prints the difference, because `cv::norm` requires both matrices to have the same type. Which edges disappear from *Sobel: Gradient X*?
2. Compute the Euclidean magnitude with `cv::magnitude` on the gradients in `CV_32F` and compare it with the L1 approximation. At which edge orientations do they differ most?
3. Pass `ksize = -1` in the calls for G<sub>x</sub> and G<sub>y</sub> to use Scharr, with `scale = 0.25`, because its weights add up to four times more and without it a quarter of the image saturates. Can you tell the difference on slanted edges?
4. Replace the Sobel masks with the Prewitt masks of the book in the manual method. What changes in the textured areas?

<a id="08_02"></a>
## 08_02 · Canny detector

Code: [`08_02_canny_edges`](../../08_edge_detection/08_02_canny_edges/main.cpp)

Converts a color image to gray and applies Canny to it twice with the same thresholds (50 and 150): directly, and after a 5 × 5 Gaussian smoothing with σ = 1.4. This shows the effect of the first stage of the algorithm, which `cv::Canny` does not perform on its own.

### Build and run

```bash
cmake --build vision_examples/build --target 08_02_canny_edges   # or: make, in the example folder
cd vision_examples/bin
./08_02_canny_edges                  # building_facade.png
./08_02_canny_edges my_photo.jpg     # any color image
```

Five numbered windows open: the color original, the gray image, *3. Canny Edges (Direct)*, the smoothed image and *5. Canny Edges (After Blur)*. Any key closes them. The thresholds are fixed in the code: there are no trackbars.

### What to look at

The program writes nothing to the console. Compare windows 3 and 5.

- **Without smoothing, texture turns into edges.** Fine details and noise in the facade pass the high threshold at many points, and hysteresis keeps them because they form connected chains. If you count the white pixels of the two maps with `cv::countNonZero`, you get 275 322 without smoothing and 151 103 after the Gaussian, out of 1 572 528 pixels.
- **The edges that survive smoothing are those of the structure**: the moldings, the arches and the windows. They are still one pixel wide, because non-maximum suppression acts after the smoothing.

### How it works

```cpp
void cv::Canny(cv::InputArray image, cv::OutputArray edges,
               double threshold1, double threshold2,
               int apertureSize = 3, bool L2gradient = false);
```

- `image`: 8-bit image. The example passes the gray one.
- `edges`: the edge map, binary (0 or 255), of the same size.
- `threshold1`, `threshold2`: the low and high hysteresis thresholds (50 and 150 in the example). Their order does not matter, OpenCV takes the smaller one as T<sub>L</sub>. The recommended ratio T<sub>H</sub>/T<sub>L</sub> is between 2:1 and 3:1, and here it is 3:1.
- `apertureSize`: size of the internal Sobel mask, 3, 5 or 7.
- `L2gradient`: with `true` the magnitude is computed as √(G<sub>x</sub>² + G<sub>y</sub>²), and with `false`, the default, as |G<sub>x</sub>| + |G<sub>y</sub>|.

`cv::Canny` **does not smooth the image**. The first stage of the original algorithm is a Gaussian filter, but the OpenCV function only applies the Sobel of `apertureSize`. If the image is noisy, you must pass it through a `cv::GaussianBlur` first, as the second version of the example does:

```cpp
cv::GaussianBlur(gray, blurred, cv::Size(5, 5), 1.4);
cv::Canny(blurred, edges_blurred, 50, 150, 3, false);
```

Without that step, noise produces spurious edges that hysteresis can no longer tell apart from the true ones, because they also form connected chains. `cv::Canny` does not smooth on its own, and the difference between windows 3 and 5 shows it.

### Things to try

1. Try the pairs (25, 75) and (100, 300) on the smoothed version, which keep the same 3:1 ratio. Which edges of the facade are lost first?
2. Add a trackbar with `cv::createTrackbar` for the high threshold and keep the low one at a third of it. From which value do the outlines of the windows start to break?
3. Raise the σ of the Gaussian to 3, with `cv::Size()` instead of `cv::Size(5, 5)` so that the kernel grows with it, and lower the thresholds to (15, 45), because smoothing weakens the gradient. Which details disappear, and how far do the remaining edges move?
4. Pass `L2gradient = true`. Does the map change on slanted edges?

<a id="08_03"></a>
## 08_03 · Laplacian operator

Code: [`08_03_laplacian_edges`](../../08_edge_detection/08_03_laplacian_edges/main.cpp) and [`points_lines.cpp`](../../08_edge_detection/08_03_laplacian_edges/points_lines.cpp)

Repeats the scheme of [08_01](#08_01) with the second-order operator: it applies by hand the 4-neighbor and the 8-neighbor Laplacian masks with `cv::filter2D`, and then calls `cv::Laplacian`. It shows the absolute value of each result and, from the signed response, the map of edges its zero crossings give. The folder holds another program, `points_lines.cpp`, which detects isolated points and lines in four orientations with 3 × 3 masks.

### Build and run

```bash
cmake --build vision_examples/build --target 08_03_laplacian_edges 08_03_laplacian_edges_points_lines   # or: make, in the example folder
cd vision_examples/bin
./08_03_laplacian_edges                  # building_facade.png
./08_03_laplacian_edges my_photo.jpg     # any color image
./08_03_laplacian_edges_points_lines     # points and lines, on a synthetic scene
```

`08_03_laplacian_edges` opens seven windows: the color original, the gray image, *Manual: Laplacian 4-connected*, *Manual: Laplacian 8-connected*, *OpenCV: Laplacian (ksize=1)* and the two maps of edges, *Zero crossings* and *Zero crossings after smoothing (sigma = 1, 5x5)*. Any key closes them.

`08_03_laplacian_edges_points_lines` opens one, *Points and lines*, with the scene and the pixels each of the five masks marks. The yellow circles only show where the points are, since each one is a single pixel. Its thresholds are changed with `--point` (1000) and `--line` (800).

### What to look at

Output of `./08_03_laplacian_edges`:

```
Zero crossings, sigma = 0, window 3x3: t = 91.0, 2.48 % of the pixels
Zero crossings, sigma = 1, window 3x3: t = 23.2, 0.40 % of the pixels
Zero crossings, sigma = 1, window 5x5: t = 23.2, 3.56 % of the pixels
```

Output of `./08_03_laplacian_edges_points_lines`:

```
Absolute response of each mask (rows) on each structure (columns)
                   point  horizontal    vertical  45 degrees 135 degrees
point               1120         840         840         840         840
horizontal           280         840           0           0           0
vertical             280           0         840           0           0
45 degrees           280           0           0         840           0
135 degrees          280           0           0           0         840
Mask point,       threshold 1000: 4 pixels
Mask horizontal,  threshold  800: 156 pixels
Mask vertical,    threshold  800: 156 pixels
Mask 45 degrees,  threshold  800: 98 pixels
Mask 135 degrees, threshold  800: 98 pixels
Mask point,       threshold  800: 520 pixels
```

- **The manual 4-neighbor mask and `cv::Laplacian` match.** The example uses the mask with a positive center (+4) and OpenCV the one with a negative center (−4) of the book, so the signed results are opposite. After the absolute value, the two windows are identical.
- **The Laplacian marks both sides of each edge.** A step gives a positive lobe and a negative one, and with the absolute value both look white, with the zero crossing, which is where the edge lies, dark between them.
- **The 8-neighbor version responds more**, because it also adds the diagonals: edges and the noise of flat areas come out brighter. Its mean response is more than twice that of the 4-neighbor one.
- **Noise shows more than with Sobel.** The first five windows do not smooth before differentiating, and the second derivative amplifies high frequencies more than the first.
- **The zero crossings turn the response into edges.** A pixel is marked if it is below −t and some neighbor is above +t, or the other way around. Asking for contrast on both sides discards the crossings of the noise, which swings around zero without going far from it.
- **After smoothing, the window has to grow.** With σ = 1 the two lobes move apart, and a 3 × 3 window no longer reaches from one to the other: it is left with 0.40 % of the pixels. With 5 × 5 it marks 3.56 %, and the outlines are more continuous than without smoothing.
- **Each line mask responds only to its orientation**: 840 on its own and 0 on the other three. It also responds on an isolated point, but with a third of that.
- **The point mask is not selective.** It gives 1120 on a point and 840 on a line, because it is the 8-neighbor Laplacian. What isolates the points is the threshold: with 1000 the four of them are left, and with 800 whole lines get in and there are 520 pixels.

### How it works

```cpp
void cv::Laplacian(cv::InputArray src, cv::OutputArray dst, int ddepth,
                   int ksize = 1, double scale = 1, double delta = 0,
                   int borderType = cv::BORDER_DEFAULT);
```

- `ddepth`: as in `cv::Sobel`, signed (`CV_16S` in the example). Here it matters even more, because what locates the edge is the **zero crossing**, and without negative values there is no crossing to detect.
- `ksize`: with 1, the default, the 3 × 3 4-neighbor mask of the book is used. With larger odd values, OpenCV differentiates twice with Sobel masks of that size.
- `scale`, `delta`, `borderType`: as in `cv::Sobel`.

The two manual masks are:

```cpp
// 4 neighbors       // 8 neighbors
//  0 -1  0           // -1 -1 -1
// -1  4 -1           // -1  8 -1
//  0 -1  0           // -1 -1 -1
```

The sign is a convention: with a positive center you compute −∇²f, and the zero crossing falls in the same place. It pays to smooth first, because the second derivative amplifies noise more than the first. That combination is the LoG of the book.

The zero crossings are looked for on the signed Laplacian, in `CV_32F`. `zeroCrossings` first discards the pixels whose absolute value does not exceed t. For the ones left, it takes with `cv::minMaxLoc` the minimum and the maximum of their neighborhood:

```cpp
cv::minMaxLoc(laplacian(around), &lowest, &highest);
if (value < 0 ? highest > threshold : lowest < -threshold) {
  edges.at<uchar>(y, x) = 255;
}
```

- `around`: the 3 × 3 or 5 × 5 window centered on the pixel, without the part that falls outside the image.
- `lowest`, `highest`: if the pixel is negative, a neighbor above +t is needed, and looking at the maximum is enough. If it is positive, the minimum.
- `threshold` is t, the 95th percentile of the absolute value of the response. A fixed threshold would not allow a comparison, because smoothing shrinks the response: t drops from 91 to 23.

In `points_lines.cpp`, each line mask has twos along its orientation and −1 elsewhere, and the point mask, an 8 surrounded by −1. They all add up to zero, and that is why they do not respond on flat areas. They are applied with `cv::filter2D` and a `CV_32F` output, so that nothing saturates.

### Things to try

1. Smooth with `cv::GaussianBlur` (σ = 1 and σ = 2) before `cv::Laplacian`. What happens to the noise of flat areas, and to the width of the edges?
2. Display the signed result instead of the absolute value (`lap.convertTo(out, CV_8U, 0.5, 128)`). On which side of each edge is the positive lobe?
3. Change the percentile of the zero crossings from 95 to 90 and to 99. Which edges of the facade disappear first? Then try `./08_03_laplacian_edges_points_lines --line=200`: what else does each mask mark?
4. Try `ksize = 3` and `ksize = 5`. Does the result look like smoothing first?

<a id="08_04"></a>
## 08_04 · Contour extraction

Code: [`08_04_contour_extraction`](../../08_edge_detection/08_04_contour_extraction/main.cpp)

Smooths the coins image, gets its edge map with Canny (thresholds 50 and 100) and extracts the contours of that map with `cv::findContours`, which turns the loose pixels of a detector into lists of points. It draws them on black and on the original image, and counts how many it has found.

### Build and run

```bash
cmake --build vision_examples/build --target 08_04_contour_extraction   # or: make, in the example folder
cd vision_examples/bin
./08_04_contour_extraction                  # coins.png
./08_04_contour_extraction my_photo.jpg     # any color image
```

Six windows open: the original, the gray image, the smoothed one, *Canny Edges*, *Contours Only* (contours in red on black) and *Contours Overlay* (contours in green over the image). Any key closes them.

### What to look at

```
Image loaded: 1448x1086 pixels

Total contours found: 549

Press any key to exit...
```

- **Over five hundred contours for eight coins.** `cv::findContours` traces the boundary of every **white** region, and a Canny edge is a white stroke one pixel wide, not a filled region: the contour goes round the stroke on both sides, and a closed stroke gives two contours, the outer one and that of the hole. Any detail Canny marks inside a coin adds its own.
- **To count objects you have to start from regions, not edges.** With a thresholded image each coin is a solid region and gives a single outer contour. That is what [08_05](#08_05) and example 10_02 of chapter 10 do.

### How it works

```cpp
void cv::findContours(cv::InputArray image,
                      cv::OutputArrayOfArrays contours,
                      cv::OutputArray hierarchy, int mode, int method,
                      cv::Point offset = cv::Point());
```

- `image`: single-channel binary image (here, the Canny map). Every non-zero pixel counts as white, and the function traces the boundary of each white region.
- `contours`: a vector of vectors of `cv::Point`, with the list of points of each contour.
- `hierarchy`: one `cv::Vec4i` per contour with the indices of the next, the previous, the first child and the parent (−1 if there is none). It tells which contour is the hole of which.
- `mode`: which contours are returned. `cv::RETR_EXTERNAL` only the outer ones, `cv::RETR_LIST` all of them without hierarchy and `cv::RETR_TREE`, the one in the example, all of them with their full hierarchy.
- `method`: how the points are stored. `cv::CHAIN_APPROX_SIMPLE`, the one in the example, compresses straight runs to their end points, and `cv::CHAIN_APPROX_NONE` keeps every pixel.

The algorithm is the border following of Suzuki and Abe (1985), which besides tracing each contour builds the nesting hierarchy. To draw them:

```cpp
cv::drawContours(img, contours, -1, cv::Scalar(0, 0, 255), 2, cv::LINE_8, hierarchy, 5);
```

Index −1 asks for all contours, and `maxLevel` tells how many levels of the hierarchy are drawn, counting that of the outermost contours as the first. There are five in `coins.png`, so with 5 all 549 come out. With 4 the seven deepest would be missing, and with 1 only the circles of the coins would show: their outer edge is a closed stroke, and the contours of the relief are nested further in. That is what OpenCV 4.6 does. In 4.10, index −1 draws them all and `maxLevel` has no effect.

### Things to try

1. Replace `cv::RETR_TREE` with `cv::RETR_EXTERNAL`. How many contours are left?
2. Replace Canny with `cv::threshold` using a threshold of 170 and `cv::THRESH_BINARY_INV`. How many contours come out now, and how many have an area larger than that of a small coin (`cv::contourArea`)?
3. Walk through `hierarchy` and count the contours with and without a parent. Does it fit the idea that each closed stroke gives two?
4. Replace `cv::CHAIN_APPROX_SIMPLE` with `cv::CHAIN_APPROX_NONE` and add up the points of all contours in both cases. How much does the compression save?

<a id="08_05"></a>
## 08_05 · Chain code

Code: [`08_05_chain_code`](../../08_edge_detection/08_05_chain_code/main.cpp)

Binarizes an image with four shapes (a square, a circle, a triangle and a diamond), extracts their outer contours and builds the 8-direction Freeman code of each one, with its first difference. It prints both and draws the directions as arrows on the contour.

### Build and run

```bash
cmake --build vision_examples/build --target 08_05_chain_code   # or: make, in the example folder
cd vision_examples/bin
./08_05_chain_code                     # shapes.png
./08_05_chain_code my_silhouette.png   # any image with dark objects on a light background
```

The default image is `data/shapes.png`, four black shapes on white. Five windows open: the original, the gray image, the binary one (threshold of 127, inverted), *Contours with Landmarks* and *Chain Code Directions*. In the last two, the red circle is the starting point of each contour and the blue one its centroid (the mean of its points). In the last one, the red arrows, one every few points, are the directions of the code. Any key closes them.

### What to look at

```
Total contours found: 4

--- Contour #1 ---
  Points: 272
  Area: 4300.00 pixels²
  Chain Code Length: 272
  Chain Code: 56565655656556565655656556565655656556565655656565... (272 total)
  First Diff: 21717170171701717170171701717170171701717170171717... (272 total)

--- Contour #2 ---
  Points: 280
  Area: 9800.00 pixels²
  Chain Code Length: 280
  Chain Code: 55555555555555555555555555555555555555555555555555... (280 total)
  First Diff: 20000000000000000000000000000000000000000000000000... (280 total)

--- Contour #3 ---
  Points: 280
  Area: 7704.00 pixels²
  Chain Code Length: 280
  Chain Code: 54444444454444544545454545455455555555556556565656... (280 total)
  First Diff: 27000000017000170171717171710710000000001701717171... (280 total)

--- Contour #4 ---
  Points: 400
  Area: 10000.00 pixels²
  Chain Code Length: 400
  Chain Code: 66666666666666666666666666666666666666666666666666... (400 total)
  First Diff: 20000000000000000000000000000000000000000000000000... (400 total)
...
```

The contours come out in reverse reading order of their starting points: 1 is the triangle, 2 the diamond, 3 the circle and 4 the square. At the end the legend of the eight directions is printed.

- **Each straight side is a run of a single digit.** The square starts at its top-left corner and goes down its left side (6), and the diamond starts at its top vertex and goes down diagonally to the left (5). The contour is traversed counterclockwise as seen on the screen.
- **A line that is not horizontal, vertical or diagonal alternates two neighboring directions**: the side of the triangle is 5656565565..., with the 6 isolated among the 5s. The circle goes through every direction.
- **The first difference is zero along a horizontal, vertical or diagonal side** and only changes at the turns. Since rotating the shape by 90° adds the same constant to every digit, the first difference does not change with those rotations. With 45° it does: the grid draws the shape again, and the 400 steps of the square become the 280 of the diamond.
- **There is one digit per contour point**: 400 steps for the square and 280 for the diamond, as the book says. The last step goes from the last point back to the first, which is why the first difference, circular as well, starts with 2: the 90° turn at the starting corner. The area is that of the polygon through the pixel centers: 10000 for a square that covers 101 × 101 pixels.

### How it works

There is no OpenCV function that computes the chain code: the example walks the list of points that `cv::findContours` returns and turns each step into one of the eight directions.

```cpp
std::vector<int> computeChainCode(const std::vector<cv::Point> & contour);
```

For each pair of consecutive points it computes `dx` and `dy`, which are always −1, 0 or 1, and turns them into a digit: 0 to the east and the rest counterclockwise (2 up, 4 west, 6 down). The y axis of the image grows downwards, so "up" is `dy = -1`. A `CV_Assert` checks that no step is longer than one pixel.

The contour must be extracted with `cv::CHAIN_APPROX_NONE`:

```cpp
cv::findContours(binary, contours, hierarchy, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_NONE);
```

With `cv::CHAIN_APPROX_SIMPLE`, the usual option, only the end points of each straight run are kept, the steps are no longer one pixel long and the chain code loses its meaning. `cv::RETR_EXTERNAL` keeps the silhouette of each shape.

`computeFirstDifference` subtracts from each digit the previous one, modulo 8, also circularly (the first one is compared with the last), and the area is computed with the shoelace formula on the same points, which is what `cv::contourArea` does internally. Before all that, `cv::threshold` with a fixed threshold of 127 and `cv::THRESH_BINARY_INV` leaves the shapes white, which is what `cv::findContours` expects.

### Things to try

1. Remove from `computeChainCode` the step that closes the contour (let the loop stop at the last but one point). Does any turn disappear from the first difference of the square? And what changes in that of the triangle?
2. Compute the direction histogram of each contour. Do the square and the diamond have the same profile shifted by one bin?
3. Normalize the code with respect to the starting point: of all its circular rotations, keep the smallest. Does the square give the same code if you start from another corner?
4. Replace `cv::CHAIN_APPROX_NONE` with `cv::CHAIN_APPROX_SIMPLE`. Print `contours[i].size()` before the call to `computeChainCode`: how many points are left in the square, and what does the `CV_Assert` do?

---

[Guide index](README.md) · [Versión en español](../es/08_edge_detection.md)
