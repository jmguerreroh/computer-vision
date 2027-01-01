# Chapter 11 · Morphological operations

[Versión en español](../es/11_morphological_operations.md) · [Guide index](README.md)

Guide to the examples of chapter 11 of the book. Each section covers one example of the [`11_morphological_operations`](../../11_morphological_operations/) folder: what it does, how to run it, what output to expect, how it works and what to try next. The commands are written from the root of the repository, with the examples already configured as the [installation guide](installation.md) explains.

Almost every example is interactive: it opens a window with trackbars that control the operation and, in most of them, the shape of the structuring element (SE) or its size. Moving them is the fastest way to see the effect of the SE size, which the figures of the book can only show frozen. The exceptions are [11_04](#11_04) and [11_08](#11_08), which run everything at once and print their figures to the console.

| Example | What it does | Book section |
|---------|--------------|--------------|
| [11_01](#11_01) | Erodes or dilates an image with an SE of adjustable shape and size | *Dilation and erosion* |
| [11_02](#11_02) | Computes the inner contour, the outer contour and the gradient by hand, and checks that they add up | *Morphological contours and gradient* |
| [11_03](#11_03) | Looks for right-angle corners with Hit-or-Miss and lets you rotate the image | *Hit-or-Miss transform* |
| [11_04](#11_04) | Implements Zhang-Suen thinning and compares it with OpenCV's | *Zhang-Suen algorithm* |
| [11_05](#11_05) | Fills the connected region under the mouse with one click | *Hole filling* |
| [11_06](#11_06) | Steps through the five compound operations of `cv::morphologyEx` | *Opening and closing*, *Morphological contours and gradient*, *Top-hat: separating the object from its illumination* |
| [11_07](#11_07) | Removes the uneven lighting of a page with a black-hat before thresholding it | *Top-hat: separating the object from its illumination* |
| [11_08](#11_08) | Separates touching coins with the distance transform and watershed | *Watershed segmentation* |

<a id="11_01"></a>
## 11_01 · Dilation and erosion

Code: [`11_01_erode_dilate`](../../11_morphological_operations/11_01_erode_dilate/main.cpp)

Applies an erosion or a dilation to a silhouette, with the operator, the shape of the SE and its size driven by three trackbars. These are the two primitive operations of the chapter: all the others are built by chaining them.

### Build and run

```bash
cmake --build vision_examples/build --target 11_01_erode_dilate   # or: make, in the example folder
cd vision_examples/bin
./11_01_erode_dilate                  # horse.png
./11_01_erode_dilate my_photo.jpg     # any image, read in color
```

A single window opens, *Erode and Dilate Demo*, with three trackbars: *Operator* (0 erosion, 1 dilation), *Element* (0 rectangle, 1 cross, 2 ellipse) and *Kernel size* (n, from 0 to 21, for an SE of side 2n + 1). It starts with an erosion with the 3 × 3 rectangle. Every trackbar move recomputes the result, and any key closes the window. Images larger than 800 pixels on a side are reduced only for display: the operation always runs at full size.

### What to look at

The program prints nothing to the console: everything is in the window. The horse of `horse.png` is bright on a dark background.

- **Erosion shrinks the horse and dilation fattens it**, by n pixels per side with an SE of side 2n + 1. With erosion, the parts narrower than the SE disappear completely, and with dilation the narrow inlets are filled and nearby parts merge.
- **At small sizes, the shape of the SE is hard to tell apart.** The ellipse is rasterized on the grid: the 3 × 3 one is identical to the cross, and the 5 × 5 one is a 5 × 3 block with one pixel sticking out above and one below. You have to raise *Kernel size* for the ellipse to start being round and to see the difference with the rectangle, which leaves right-angled corners.
- **With a color image, the operation runs channel by channel.** It is the gray-level morphology of the chapter repeated three times. The result looks fine, but it can invent colors: the maximum of the red and the maximum of the blue in a neighborhood need not come from the same pixel.

### How it works

The SE comes from `cv::getStructuringElement`:

```cpp
cv::Mat cv::getStructuringElement(int shape, cv::Size ksize,
                                  cv::Point anchor = cv::Point(-1, -1));
```

- `shape`: `cv::MORPH_RECT`, `cv::MORPH_CROSS` or `cv::MORPH_ELLIPSE`, the elements of the *Structuring elements* section. The example picks it with the trackbar position, which is the index into the `SHAPES` table: that way it does not depend on the numeric value of those constants.
- `ksize`: the example builds it as 2n + 1 from the trackbar. The odd side is no whim: it guarantees that the SE has an exact center and that the operation does not shift the object by half a pixel.
- `anchor`: the origin of the SE. With `cv::Point(-1, -1)`, the default, the center is used. The example explicitly passes `cv::Point(n, n)`, which is the same point. Reread the book's box on the anchor before moving it.

Erosion and dilation have the same signature:

```cpp
void cv::erode(cv::InputArray src, cv::OutputArray dst,
               cv::InputArray kernel,
               cv::Point anchor = cv::Point(-1, -1), int iterations = 1,
               int borderType = cv::BORDER_CONSTANT,
               const cv::Scalar & borderValue =
                   cv::morphologyDefaultBorderValue());
```

- `kernel`: the SE, the matrix of ones and zeros returned by `cv::getStructuringElement`. With `cv::Mat()` a 3 × 3 square is used.
- `anchor`: as in `cv::getStructuringElement`.
- `iterations`: applies the operation several times in a row. With the 3 × 3 square, n iterations are equivalent to a single one with a square of side 2n + 1, because `A ⊖ B ⊖ B = A ⊖ (B ⊕ B)`, and they are also cheaper: two erosions with the 3 × 3 one examine 18 pixels for each image pixel, and one with the 5 × 5 one, 25.
- `borderType`, `borderValue`: what is assumed to lie outside the image. The default, `cv::morphologyDefaultBorderValue()`, acts as +∞ for erosion and as −∞ for dilation, so the border neither erodes nor dilates on its own. With `cv::BORDER_CONSTANT` and value 0, on the other hand, every erosion would eat a frame of the image.

The example calls one or the other according to the *Operator* trackbar:

```cpp
if (morph_operator == 0) {
  cv::erode(app.src, app.dst, element);
} else {
  cv::dilate(app.src, app.dst, element);
}
```

### Things to try

1. With *Kernel size* at 1, switch between the cross and the ellipse. Does anything change? From what size on can you tell them apart?
2. Replace the erosion with three iterations of the 3 × 3 square (`cv::erode(app.src, app.dst, element, cv::Point(-1, -1), 3)`) and compare it with a single erosion with the 7 × 7 one, counting with `cv::countNonZero` the pixels where they differ. Does the same happen with the cross?
3. Run it on `../../data/fruits.jpg` with a large dilation. Do colors that were not in the image appear at the edges of the fruit?
4. Pass `cv::BORDER_CONSTANT` with `cv::Scalar(0)` as the border to the erosion. What happens to the frame of the image as the SE grows?

<a id="11_02"></a>
## 11_02 · Morphological contours

Code: [`11_02_morphological_contours`](../../11_morphological_operations/11_02_morphological_contours/main.cpp)

Extracts by difference the inner contour (what erosion would remove) and the outer contour (what dilation would add), and at the third trackbar position joins them into the morphological gradient, also computed by hand, without `cv::MORPH_GRADIENT`. This shows that the two halves of the gradient are different operations, that each one lives on one side of the boundary and that together they rebuild it.

### Build and run

```bash
cmake --build vision_examples/build --target 11_02_morphological_contours   # or: make, in the example folder
cd vision_examples/bin
./11_02_morphological_contours                  # horse.png
./11_02_morphological_contours my_photo.jpg     # any image, read in color
```

A window opens, *Morphological Contours Demo*, with three trackbars: *Operator* (0 inner contour, 1 outer contour, 2 gradient), *Element* (0 rectangle, 1 cross, 2 ellipse) and *Kernel size* (n, for an SE of side 2n + 1). It starts with the inner contour and the 3 × 3 rectangle. Any key closes it.

### What to look at

While the *Operator* trackbar is at 0 or 1, the program prints nothing. When it is moved to 2 (gradient), every recomputation prints a line with two checks:

```
gradient vs internal + external: 0 px differ; gradient vs MORPH_GRADIENT: 0 px differ
```

- **Both checks give 0**, with any shape and size of the SE. Adding the two contours gives the gradient, because (δ − s) + (s − ε) = δ − ε, and the hand-made version matches OpenCV's.
- **The thickness of the contour is set by the SE, not by the image**: with the 3 × 3 one it is one pixel thick, and with one of side 2n + 1, n pixels.
- **Values add up, but pixel counts do not.** `horse.png` is an almost binary silhouette, with nearly all of its intermediate levels on the smoothed border. There a pixel can fall in both contours at once, which is why the program compares values and does not count pixels.

On a gray-level photograph the same code still works and returns the morphological gradient, which is one more edge detector (chapter 8).

### How it works

The three contours are `cv::Mat` subtractions:

```cpp
cv::erode(app.src, eroded, element);
cv::dilate(app.src, dilated, element);

cv::Mat internal = app.src - eroded;   // what erosion would remove
cv::Mat external = dilated - app.src;  // what dilation would add
app.dst = dilated - eroded;            // both contours together
```

The order of the subtraction matters: subtracting two 8-bit `cv::Mat` **saturates** at 0 and never produces negatives, and written the other way round each of the three would give a black image. Writing `dst = a - b` does not build the difference and assign it: it builds a `cv::MatExpr`, which is evaluated on assignment and writes the result in the type of the operands. With `CV_8U`, each element goes through `cv::saturate_cast<uchar>`, which clips to [0, 255] instead of overflowing. That is why 30 − 200 gives neither −170 nor 86 (the wrapped-around byte), but 0. It is a deliberate choice: in an image, a value that falls below the range is black and one that goes above it is white, whereas overflow would produce a jump from white to black in the middle of a gradient.

A saturated subtraction cannot be undone: once at 0, there is no telling how far below it went. When the magnitude of the difference matters, regardless of sign, the function is `cv::absdiff` (used in [11_04](#11_04)). When the sign matters, you have to leave unsigned 8 bits before subtracting, with `cv::subtract(a, b, dst, cv::noArray(), CV_16S)`.

Here no subtraction saturates, because the dilation is never smaller than the original nor the original smaller than the erosion, and the sum identity is exact. The check uses a helper, `countPixels`, which counts the pixels with any non-zero channel (`cv::countNonZero` only accepts one channel, and the image is read in color), applied to `app.dst != internal + external` and to `app.dst != reference`, where `reference` comes from `cv::morphologyEx`, which takes the image, the operation (here `cv::MORPH_GRADIENT`) and the SE, and which [11_06](#11_06) covers in full.

### Things to try

1. Reverse the order of one of the subtractions (`eroded - app.src`). What comes out? Repeat the subtraction with `cv::absdiff` and with `cv::subtract` to `CV_16S`.
2. Count with `cv::countNonZero` (converting the image to gray first) the pixels of the inner contour, of the outer contour and of the gradient. Do the first two add up to the third? Why not?
3. Binarize the image with `cv::threshold` before operating and repeat the previous count. Does the answer change?
4. Run it on `../../data/building_facade.png` with the gradient and compare it with the Sobel gradient magnitude of chapter 8. How are they alike?

<a id="11_03"></a>
## 11_03 · Hit-or-Miss transform

Code: [`11_03_hit_or_miss`](../../11_morphological_operations/11_03_hit_or_miss/main.cpp)

Looks for the four right-angle corners of the *Hit-or-Miss transform* section on an image with a square, a circle, a triangle and a diamond, and lets you rotate it with a trackbar. The operation is a single call, because OpenCV packs the two structuring elements into one signed kernel.

### Build and run

```bash
cmake --build vision_examples/build --target 11_03_hit_or_miss   # or: make, in the example folder
cd vision_examples/bin
./11_03_hit_or_miss                  # shapes.png
./11_03_hit_or_miss my_shapes.png    # dark shapes on a light background
```

The image is read in gray and binarized with a fixed, inverted threshold of 127, so it expects dark shapes on a light background. A window opens, *Hit-or-Miss Demo*, with the binary image, a red circle on every match and the count written at the top. It has two trackbars: *Corner* (0 top left, 1 top right, 2 bottom left, 3 bottom right) and *Rotation* (0 to 45 degrees). Any key closes it.

### What to look at

```
=== Hit-or-Miss: right-angle corners ===
  top-left: 1 match(es)
  top-right: 1 match(es)
  bottom-left: 1 match(es)
  bottom-right: 1 match(es)

Every match is on the square. The circle, the triangle and the
diamond have no axis-aligned right angle, so they score zero:
Hit-or-Miss detects one configuration, not a 'corner' in general.

Move the rotation trackbar to see the other side of that
rigidity: rotating the image turns every edge into a staircase,
steps of the CIRCLE start matching the corner pattern, and at
10 degrees the real corner of the square is no longer found. Past
that, matches on every shape come and go with the angle.
top-left corner, 0 deg: 1 match(es)
```

Every trackbar move adds a line like the last one. With the top-left corner, at 3 and at 10 degrees:

```
top-left corner, 3 deg: 3 match(es)
top-left corner, 10 deg: 3 match(es)
```

- **Unrotated, each mask finds exactly one match, and all four fall on the square.** The circle, the triangle and the diamond score zero: they have no axis-aligned right angle. The operation detects one specific pixel configuration, not "a corner" in general.
- **When rotated, the rigidity backfires.** At just 3 degrees there are already three matches, two of them on the rasterized edge of the circle, which turns into a staircase whose steps fit the pattern. At 10 degrees the top-left mask no longer finds the corner of the square, and the three matches are on the circle. Hit-or-Miss does not fail with a warning: it fails by returning wrong matches.

### How it works

The four masks are written with the comma initializer of `cv::Mat_`:

```cpp
// +1 must be object, -1 must be background, 0 don't care
const cv::Mat corner = (cv::Mat_<schar>(3, 3) << -1, -1, -1,
                                                 -1,  1,  1,
                                                 -1,  1,  1);

cv::morphologyEx(binary, found, cv::MORPH_HITMISS, corner);
```

- The kernel must be of a **signed** type, such as `cv::Mat_<schar>`. With a `uchar` one, the −1 entries become 255, which OpenCV ignores as if they were "don't care", and the operation degenerates into an erosion with only the +1 entries.
- The input image must be binary and of type `CV_8UC1`: that is why the example reads it in gray and thresholds it with `cv::THRESH_BINARY_INV`, since the shapes are dark.
- The output is another binary image, with one pixel set for each match, and the count comes from `cv::countNonZero`. A single pixel is invisible, so the example draws a red circle on each one.
- The four masks are the same one rotated by 90 degrees. With a full set of orientations, and deleting what it detects, Hit-or-Miss becomes the thinning of the book.

The rotation is done by `cv::warpAffine` with `cv::INTER_NEAREST` (chapter 7). Any other interpolation would create gray pixels along the edges, and the image would stop being binary.

### Things to try

1. Declare the mask as `cv::Mat_<uchar>` instead of `cv::Mat_<schar>`. How many matches does it give now? Which operation does the result match?
2. Move the rotation trackbar one degree at a time between 0 and 10 with each of the four masks. Which corners of the square stop being found, and at what angles?
3. Change the center of the mask to 0 (don't care). What new matches appear?
4. Design a mask that detects the end points of a one-pixel-thick line and try it on the skeleton of [11_04](#11_04).

<a id="11_04"></a>
## 11_04 · Skeleton by thinning

Code: [`11_04_skeletonization`](../../11_morphological_operations/11_04_skeletonization/main.cpp)

Implements the Zhang-Suen algorithm by hand and compares it with OpenCV's: it times both versions and counts how many pixels they differ in. It also computes the Guo-Hall skeleton, a variant with different conditions. Counting the differing pixels is the honest way to check that your own implementation is correct and not just plausible.

### Build and run

```bash
cmake --build vision_examples/build --target 11_04_skeletonization   # or: make, in the example folder
cd vision_examples/bin
./11_04_skeletonization                   # star.png
./11_04_skeletonization my_silhouette.png # bright shape on a dark background
```

It needs the `ximgproc` module of `opencv_contrib` (on Ubuntu, the `libopencv-contrib-dev` package). The image is read in gray and binarized with a fixed threshold of 127, so it expects a bright shape on a dark background. A window opens, *Thinning Comparison*, with a 2 × 2 grid: the binary image and the manual skeleton at the top, and OpenCV's Guo-Hall and Zhang-Suen skeletons at the bottom, with the skeleton in red. If the manual and OpenCV versions differ, another window shows the differing pixels. Any key closes them.

### What to look at

```
=== Thinning Comparison ===
Manual Zhang-Suen: 93 iterations, 101 ms
OpenCV Zhang-Suen: 373 ms
Manual is 3.69307x faster than OpenCV
Difference (Manual vs OpenCV): 0 pixels
Difference (Zhang-Suen vs Guo-Hall): 2353 pixels
```

- **The manual implementation matches OpenCV's pixel for pixel**: 0 pixels of difference. That is why the difference window does not open.
- **Guo-Hall is not Zhang-Suen.** Both give a one-pixel-thick skeleton of the same image, but they differ in 2353 pixels: another set of conditions removes other pixels at each pass.
- **The timings change from run to run.** In four runs the manual version took between 93 and 111 ms and OpenCV's between 356 and 411 ms (with OpenCV 4.6). The hand-made version winning here is not a rule, and with OpenCV 4.10, the one in Ubuntu 26.04, OpenCV's wins (44 ms against 98): the reliable conclusion is the one about the difference, not about the time.
- **93 iterations** are 93 pairs of sub-passes, until a full pair removes nothing.

### How it works

```cpp
void cv::ximgproc::thinning(cv::InputArray src, cv::OutputArray dst,
                            int thinningType = cv::ximgproc::THINNING_ZHANGSUEN);
```

- `src`: a single-channel **binary** image, with values 0 and 255. A gray-level image will not do, nor a binary one with values 0 and 1. That is why the example binarizes it first with `cv::threshold(original, binary, 127, 255, cv::THRESH_BINARY)`.
- `dst`: the skeleton, of the same size and type.
- `thinningType`: `cv::ximgproc::THINNING_ZHANGSUEN`, the one in the book, or `cv::ximgproc::THINNING_GUOHALL`.

The manual implementation numbers the neighbors `P1` to `P8` clockwise, starting from the top one, as the book does. `canRemove` checks the conditions (between 2 and 6 white neighbors, a single 0 → 1 transition around them and the two products of the sub-pass) and `thinningStep` runs one sub-pass. One detail there decides whether the algorithm works: **mark first, delete afterwards**. It scans the whole image noting the pixels that meet the conditions, and only when it has finished does it delete them all at once. If it deleted them on the fly, the neighborhood each pixel sees would depend on which ones had been processed before, the result would change with the scan order and connectivity could break, which is exactly what the conditions are meant to prevent.

The comparison is `cv::absdiff` between the two skeletons followed by `cv::countNonZero` (the absolute difference of [11_02](#11_02)), and the times come from `std::chrono::high_resolution_clock`.

### Things to try

1. Change `thinningStep` so that it deletes each pixel as soon as it meets the conditions, without waiting for the end of the sub-pass. In how many pixels does it differ from OpenCV now? Does the skeleton break anywhere?
2. Run it on `../../data/horse.png`. How many iterations does it need? How do they relate to the thickness of the widest part of the silhouette?
3. Call `zhangSuenThinning(skeleton_manual, true)` to watch the skeleton form iteration by iteration. Where does the thinning start?
4. Run the program several times and write down the timings. How much do they vary? What would you do to measure them more reliably?

<a id="11_05"></a>
## 11_05 · Filling with `cv::floodFill`

Code: [`11_05_flood_fill`](../../11_morphological_operations/11_05_flood_fill/main.cpp)

Fills with color the connected region under the mouse. It is the conditional dilation of the book's hole filling, solved with a queue, and the keyboard lets you change the comparison mode and the connectivity to see how far the fill reaches in each case. It is also the connected component labeling of chapter 10 reduced to a single region: `cv::floodFill` labels the one that contains the seed, and `cv::connectedComponents`, all of them.

### Build and run

```bash
cmake --build vision_examples/build --target 11_05_flood_fill   # or: make, in the example folder
cd vision_examples/bin
./11_05_flood_fill                  # fruits.jpg
./11_05_flood_fill my_photo.jpg     # any image, read in color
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
  g    - Gradient mode (compare to neighbors)
  4    - Use 4-connectivity
  8    - Use 8-connectivity

Filled 315 pixels at (256, 240)
Filled 1065 pixels at (100, 100)
Filled 19460 pixels at (400, 350)
Filled 7686 pixels at (50, 450)
```

- **The number is the value returned by `cv::floodFill`**, the area of the region in pixels. It is the way to measure, without looking, how much the fill changes when you touch the tolerance or the connectivity.
- **Fixed range versus floating range.** With a fixed range, everything that gets in resembles the seed, and the fill stops as soon as the image drifts away from it. With a floating range, each pixel is compared with its already accepted neighbor, so the front can travel along a whole gradient and end in a color that looks nothing like the starting one: it is more expressive and, for the same reason, it leaks easily.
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
- `seedPoint`, `newVal`: the seed (the clicked point) and the fill color. In gray mode, the random color is converted to luminance with 0.299 R + 0.587 G + 0.114 B.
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

<a id="11_06"></a>
## 11_06 · Compound operations

Code: [`11_06_morphology_ex`](../../11_morphological_operations/11_06_morphology_ex/main.cpp)

Steps with a trackbar through the five compound operations: opening, closing, morphological gradient, top-hat and black-hat. These are the book's sections on opening and closing, on contours and on top-hat in a single window, all built with `cv::morphologyEx` on top of the two primitives of [11_01](#11_01).

### Build and run

```bash
cmake --build vision_examples/build --target 11_06_morphology_ex   # or: make, in the example folder
cd vision_examples/bin
./11_06_morphology_ex                  # horse.png
./11_06_morphology_ex my_photo.jpg     # any image, read in color
```

A window opens, *Compound Morphological Operations Demo*, with three trackbars: *Op* (0 opening, 1 closing, 2 gradient, 3 top-hat, 4 black-hat), *Element* (0 rectangle, 1 cross, 2 ellipse) and *Kernel size* (n, for an SE of side 2n + 1). It starts with an opening with the 3 × 3 rectangle. Any key closes it.

### What to look at

The program prints nothing to the console. Raise *Kernel size* step by step with each operation:

- **Opening removes the bright parts where the SE does not fit, and closing fills the dark parts where it does not fit.** Both keep the size of what survives, unlike the plain erosion and dilation of [11_01](#11_01).
- **The gradient is a band on both sides of the boundary**, wider as the SE grows. [11_02](#11_02) splits it into its two halves.
- **Top-hat keeps exactly what the opening removes, and black-hat what the closing fills.** With a small SE almost nothing is left on the horse, and as it grows the narrow parts of the silhouette (in the top-hat) and the narrow holes and inlets (in the black-hat) appear.

### How it works

The whole example is one call:

```cpp
void cv::morphologyEx(cv::InputArray src, cv::OutputArray dst, int op,
                      cv::InputArray kernel,
                      cv::Point anchor = cv::Point(-1, -1),
                      int iterations = 1,
                      int borderType = cv::BORDER_CONSTANT,
                      const cv::Scalar & borderValue =
                          cv::morphologyDefaultBorderValue());
```

- `op`: the operation. Besides `cv::MORPH_ERODE` and `cv::MORPH_DILATE`, there are `cv::MORPH_OPEN` (erosion then dilation), `cv::MORPH_CLOSE` (the other way round), `cv::MORPH_GRADIENT` (dilation minus erosion), `cv::MORPH_TOPHAT` (original minus opening), `cv::MORPH_BLACKHAT` (closing minus original) and `cv::MORPH_HITMISS`, used by [11_03](#11_03).
- `kernel`: in top-hat and black-hat it defines what counts as a "detail". What survives is the parts where the SE does **not** fit, so choosing its size is choosing the size of the objects to extract ([11_07](#11_07)).
- `iterations`: in the compound operations it does **not** repeat the operation, but each of its halves. With 2, the opening erodes twice and then dilates twice, which is not the same as opening twice: opening twice would change nothing, because opening is idempotent.
- `anchor`, `borderType`, `borderValue`: as in `cv::erode` ([11_01](#11_01)).

The example maps the trackbar position to the operation with a table of named constants, instead of relying on the numeric values of the `enum`, which are an implementation detail of OpenCV:

```cpp
static const int OPERATIONS[] = {
  cv::MORPH_OPEN, cv::MORPH_CLOSE, cv::MORPH_GRADIENT,
  cv::MORPH_TOPHAT, cv::MORPH_BLACKHAT
};
cv::morphologyEx(app.src, app.dst, OPERATIONS[morph_operator], element);
```

### Things to try

1. Apply the same opening twice in a row and compare the result with a single one (`cv::countNonZero` on their difference). How many pixels change?
2. Pass `iterations = 2` to `cv::morphologyEx` with the 3 × 3 SE. Does it look more like the opening with the 3 × 3 one or with the 5 × 5 one?
3. Run it on `../../data/page_uneven.png` with black-hat and a large SE. What is left of the text? And of the shadow?
4. Apply an opening and then a closing with the same SE, and compare it with the reverse order. Do they give the same result?

<a id="11_07"></a>
## 11_07 · Top-hat and uneven illumination

Code: [`11_07_tophat_illumination`](../../11_morphological_operations/11_07_tophat_illumination/main.cpp)

Repeats the experiment of the book's *Top-hat* section on the same page lit from one corner: it thresholds with Otsu directly and after a black-hat, and prints how much of the image is marked each time. Trackbars change the SE size and switch between black-hat and top-hat.

### Build and run

```bash
cmake --build vision_examples/build --target 11_07_tophat_illumination   # or: make, in the example folder
cd vision_examples/bin
./11_07_tophat_illumination                  # page_uneven.png
./11_07_tophat_illumination my_page.png      # any image, read in gray
```

A window opens, *Top-hat Illumination Demo*, with a 2 × 2 grid: the original and Otsu on it at the top, and the result of the black-hat (or top-hat) and Otsu on it at the bottom, each panel with its caption. It has two trackbars: *Op* (0 black-hat, for dark ink, 1 top-hat, for bright details) and *SE size* (n, from 0 to 30, for an ellipse of side 2n + 1, starting at 12, that is, 25 × 25). Any key closes it.

### What to look at

```
=== Uneven illumination and global thresholding ===
Otsu on the original: threshold 114, marks 61.2% of the image
Anything far above the real amount of ink means Otsu has
binarized the SHADOW, not the writing.
black-hat, SE 25: Otsu at 47.0 marks 8.7% (direct Otsu marked 61.2%)
black-hat, SE 25: Otsu at 47.0 marks 8.7% (direct Otsu marked 61.2%)
```

These are the numbers of the figure in the book. The black-hat line appears twice at start-up because the first one is triggered by the initial placement of the size trackbar, and the second by the explicit call that follows it. Every trackbar move adds another one. With *SE size* at 1 (a 3 × 3 SE):

```
black-hat, SE 3: Otsu at 11.0 marks 3.0% (direct Otsu marked 61.2%)
```

- **Otsu on the original marks 61.2% of the image.** It looks for a single global threshold, 114, and with lighting that goes from shadow to light it takes the shadowed half, not the ink. Comparing that with what you expect is the way to spot the failure without looking at the image: a percentage far above the amount of ink means Otsu has binarized the shadow.
- **After the black-hat it marks 8.7%**, with the threshold at 47: the text, the frame and nothing else. The black-hat leaves the paper black and the ink white, whatever the lighting.
- **With an SE smaller than the stroke width, the method collapses.** With the 3 × 3 one, the closing no longer fills the ink, each stroke subtracts itself and only 3.0% of the image survives: the edges of the strokes are kept and their interior is lost.

### How it works

```cpp
// The SE must be larger than the ink and smaller than the scale
// at which the illumination changes
const cv::Mat element = cv::getStructuringElement(
  cv::MORPH_ELLIPSE, cv::Size(2 * morph_size + 1, 2 * morph_size + 1));
cv::morphologyEx(app.gray, corrected, cv::MORPH_BLACKHAT, element);

// The corrected image no longer carries the lighting: Otsu works again
cv::threshold(corrected, otsu_corrected, 0, 255,
              cv::THRESH_BINARY | cv::THRESH_OTSU);
```

- `cv::MORPH_ELLIPSE`: an SE with no privileged direction, which favors neither horizontal nor vertical strokes. Here the shape matters less than it seems: a 25 × 25 cross has only 49 active pixels against the ellipse's 477, and it behaves like an SE of smaller effective size, but it is enough as long as it stays larger than the stroke width. What decides is the size, not the shape.
- `cv::MORPH_BLACKHAT` and `cv::MORPH_TOPHAT`: the two of [11_06](#11_06). The *Op* trackbar switches to top-hat, which does the same with bright details on a dark background.
- The **sense of the threshold changes** between the two calls to `cv::threshold`, and it is the easiest mistake to make: on the original the ink is dark and `cv::THRESH_BINARY_INV` is needed, whereas the black-hat already returns it bright and it is thresholded with `cv::THRESH_BINARY`. Since the top-hat also gives bright details on black, the second threshold works for both.

The marked percentage is `cv::countNonZero` of the binary image divided by the number of pixels. The panels are reduced before the captions are written, so that the grid fits in 800 pixels and the text stays readable.

### Things to try

1. Raise *SE size* one step at a time from 0. From what size does the percentage settle? How thick are the strokes, then?
2. Replace `cv::MORPH_ELLIPSE` with `cv::MORPH_RECT` and with `cv::MORPH_CROSS` with the 25 × 25 SE. How much does the percentage change?
3. Set *Op* to 1 (top-hat). What does Otsu mark now? What is bright on a dark background on this page?
4. Run it on `../../data/coins.png`, which has uniform lighting. Does the black-hat improve on the direct threshold, or make it worse?

<a id="11_08"></a>
## 11_08 · Distance and watershed

Code: [`11_08_distance_watershed`](../../11_morphological_operations/11_08_distance_watershed/main.cpp)

Runs the complete pipeline of the *Watershed segmentation* section on ten coins touching in pairs, which binarization turns into five blobs: it binarizes with Otsu, cleans up with an opening, fills the holes, computes the distance transform, extracts one marker per coin from its maxima and lets the watershed share out the rest. It chains almost the whole chapter and solves the problem that the connected component labeling of chapter 10 could not handle.

### Build and run

```bash
cmake --build vision_examples/build --target 11_08_distance_watershed   # or: make, in the example folder
cd vision_examples/bin
./11_08_distance_watershed                  # coins_overlap.png
./11_08_distance_watershed my_photo.jpg     # dark objects on a light background
```

It has no trackbars. Six numbered windows open: the original (1), the binary image after the opening and the hole filling (2), the normalized distance transform (3), the sure foreground the markers come from (4), the watershed regions, each in its own color (5), and the watershed lines in red on the original (6). Any key closes them.

### What to look at

```
=== Distance Transform + Watershed ===
Interior holes filled: 694
Objects detected (foreground islands): 10

Compare windows 2 and 5: touching coins that formed a single
blob in the binary image are now separated objects.

Press any key to exit...
```

- **Ten objects out of five blobs.** In window 2, the coins that touch form a single connected region. The distance transform (window 3) puts a maximum at the center of each coin, and thresholding it leaves ten islands (window 4), one per coin: these are the ten markers.
- **694 holes filled.** The relief of the coins leaves the binary image full of holes. Each hole is background, so without filling them the distance transform would find several ridges inside one coin and the count would come out wrong: 15 objects instead of 10.
- **The boundaries fall on the edges of the color image** (window 6), because that is the image the watershed floods, not the binary one. In nine coins, that edge is their outline.
- **The 1 euro coin loses its ring** (windows 5 and 6). It is made of two metals, and the edge between them is stronger than the one between the golden ring and the background: the front of the marker stops at the silver disk, and the background takes the ring. The count is still right, because there is one marker per coin, but the area of that region is not that of the coin.

### How it works

```cpp
void cv::distanceTransform(cv::InputArray src, cv::OutputArray dst,
                           int distanceType, int maskSize,
                           int dstType = CV_32F);
```

- `src`: a binary image. Each non-zero pixel gets its distance to the nearest zero pixel.
- `dst`: the distance map, in `CV_32F`, not in 8 bits. To view it you have to normalize it (the example uses `cv::normalize` to [0, 1]), and to know its range there is `cv::minMaxLoc`, which returns the minimum and maximum of a matrix and where they are. That maximum is also the radius of the largest circle that fits inside the object.
- `distanceType`: `cv::DIST_L1`, `cv::DIST_L2` or `cv::DIST_C`, the three metrics of the book. The example uses `cv::DIST_L2`.
- `maskSize`: 3, 5 or `cv::DIST_MASK_PRECISE`. With 3 and 5, the Euclidean distance is **approximated** by propagating weights with a small mask in two scans, which is very fast. With `cv::DIST_MASK_PRECISE` it is computed exactly, at the cost of more time. For L1 and L∞ the result is already exact with any mask. The example uses 5.

```cpp
void cv::watershed(cv::InputArray image, cv::InputOutputArray markers);
```

- `image`: an 8-bit, **three-channel** image. With a single-channel one the function raises an error. The example passes the color original, because the algorithm uses the color differences between neighbors as relief, and so the boundary falls on the real edges, for better (between two coins) and for worse (between the two metals of one). The binary image converted to three channels also works: inside the coins it is flat, so nothing stops a front before the outline, and between two touching coins the boundary ends up wherever the fronts meet.
- `markers`: a `CV_32S` matrix the size of the image, which is both input and output. On input, 0 means "to be decided" and each positive value is a seed. On output, each pixel carries the label of its basin and the boundaries are −1.

The steps, in the order of the code:

1. Inverted Otsu (`cv::THRESH_BINARY_INV`, the coins are dark) and an opening with a 3 × 3 ellipse and two iterations (`OPENING_ITERATIONS`).
2. Hole filling: `cv::findContours` with `cv::RETR_CCOMP` returns two levels, the outer contours and those of the holes. Every contour with a parent is a hole, and painting it white with `cv::drawContours` closes it. It is the hole filling of the book without the need for seeds. A morphological closing would also work, but it would need an SE as large as the largest hole and it would round the outline of the coins.
3. Sure background: the dilation of the mask with three iterations (`DILATE_ITERATIONS`). What lies **outside** it is background for sure.
4. Sure foreground: the distance map thresholded at `FG_THRESHOLD = 0.5` of its maximum.
5. Unknown region: the dilation minus the sure foreground (`cv::subtract`).
6. Markers: `cv::connectedComponents` on the sure foreground.

Step 6 has a mismatch of conventions that must be bridged by hand and that is the usual source of errors: `cv::connectedComponents` labels the background as 0, but for `cv::watershed` 0 means "unknown". That is why the example adds 1 to every label, so the background becomes 1, and only then sets the unknown region to 0:

```cpp
const int num_objects = cv::connectedComponents(sure_foreground, markers) - 1;
markers += 1;                   // background goes from 0 to 1
markers.setTo(0, unknown);      // the undecided band goes back to 0
cv::watershed(src, markers);
```

`FG_THRESHOLD` is the fraction of the maximum of the distance map above which a pixel is taken as surely inside. It is the parameter of the method: if it is too low, two coins share a marker, and if it is too high, the small ones are left without one.

### Things to try

1. Change `FG_THRESHOLD` to 0.3, 0.4, 0.7 and 0.8. How many objects does it detect with each value? Between which values do the ten coins come out?
2. Comment out the loop that fills the holes. How many objects does it detect now? What do you see in window 3?
3. Pass the binary image converted to three channels (`cv::cvtColor(cleaned, x, cv::COLOR_GRAY2BGR)`) to `cv::watershed` instead of the original. What happens to the 1 euro coin? And where does the boundary between two touching coins fall now?
4. Replace `cv::DIST_L2` with `cv::DIST_L1` and with `cv::DIST_C`. Does the number of objects change?

---

[Guide index](README.md) · [Versión en español](../es/11_morphological_operations.md)
