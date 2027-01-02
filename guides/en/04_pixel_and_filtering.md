# Chapter 4 · Pixel operations and spatial filtering

[Versión en español](../es/04_pixel_and_filtering.md) · [Guide index](README.md)

Guide to the examples of chapter 4 of the book. Each section covers one example of the [`04_pixel_and_filtering`](../../04_pixel_and_filtering/) folder: what it does, how to run it, what output to expect, how it works and what to try next. The commands are written from the root of the repository, with the examples already configured as the [installation guide](installation.md) explains.

| Example | What it does | Book section |
|---------|--------------|--------------|
| [04_01](#04_01) | Computes the negative and a binary threshold walking the image pixel by pixel | *Pixel-to-pixel transformations* |
| [04_02](#04_02) | Filters with a mean mask and the two Sobel masks through `cv::filter2D` | *Convolution* |
| [04_03](#04_03) | Combines two binary circles with AND, OR, XOR and NOT | *Logical transformations* |
| [04_04](#04_04) | Applies gamma, the logarithmic curve and the negative with a look-up table and measures what it saves | *Non-linear intensity transformations* |
| [04_05](#04_05) | Runs the four smoothing filters with growing masks and compares them on salt-and-pepper noise | *Smoothing* |
| [04_06](#04_06) | Adds and corrects the three typical defects of a sensor: banding, lost lines, and dead or hot pixels | *Correction of radiometric defects* |

<a id="04_01"></a>
## 04_01 · Pixel-to-pixel operations

Code: [`04_01_point_operations`](../../04_pixel_and_filtering/04_01_point_operations/main.cpp)

Reads an image in gray and applies the two simplest pixel-to-pixel operations: the negative and a binary threshold with T = 128. Both are written as an explicit double loop, to make it plain that each output pixel depends only on the input pixel at the same position.

### Build and run

```bash
cmake --build vision_examples/build --target 04_01_point_operations   # or: make, in the example folder
cd vision_examples/bin
./04_01_point_operations                  # starry_night.png
./04_01_point_operations my_photo.jpg     # any image, read in gray
```

Three windows open: *Original*, *Inverse (Negative)* and *Binary Threshold*. Any key closes them. Large images are shown reduced to at most 800 pixels on the long side, but they are processed at full resolution.

### What to look at

```
=== Pixel-to-Pixel Transformations ===
Image size: 1405x1120

1. Applying inverse transformation...
   Formula: output = 255 - input

2. Applying binary threshold...
   Threshold value: 128
   Formula: output = (input > 128) ? 255 : 0
```

- **The negative reverses the order of the levels but loses no information.** Applying it twice gives back the original image, and bright details on a dark background become dark details on a bright one.
- **The threshold does lose it.** Of 256 levels, two remain, and what separates white from black is only the value of T. The test is strict (`input > 128`): a pixel worth exactly 128 ends up black.
- **Neither of them looks at the neighbors.** That is why the loop could visit the pixels in any order, and why both can be tabulated, as [04_04](#04_04) does.

### How it works

Both loops read each pixel with `src.at<uchar>(y, x)`, which requires a single-channel 8-bit image: hence the image is read with `cv::IMREAD_GRAYSCALE`. In practice neither operation is written this way. The negative is one line, `cv::Mat inverse = 255 - src;`, and thresholding has its own function:

```cpp
double cv::threshold(cv::InputArray src, cv::OutputArray dst,
                     double thresh, double maxval, int type);
```

- `thresh`: the threshold value.
- `maxval`: the value given to the pixels above it (255 to get a binary image).
- `type`: `cv::THRESH_BINARY` sets to `maxval` what is above the threshold, and its inverted version, `cv::THRESH_BINARY_INV`, what is not. There are also `cv::THRESH_TRUNC`, which clips the high values, and `cv::THRESH_TOZERO`, which zeroes the low ones.
- Adding `cv::THRESH_OTSU` to the type (`cv::THRESH_BINARY | cv::THRESH_OTSU`) computes the threshold from the histogram (chapter 5) with Otsu's method, developed in chapter 10 ([10_01](10_region_segmentation.md#10_01)), and the value of `thresh` is ignored.
- Returns the threshold used: the one passed or, with Otsu, the computed one.

The call equivalent to the loop of the example is `cv::threshold(src, thresholded, 128, 255, cv::THRESH_BINARY)`. Gamma or contrast do not need a walk over the image either: it is enough to tabulate the 256 possible results with `cv::LUT`, as in [04_04](#04_04).

### Things to try

1. Replace `applyInverse` with `255 - src` and `applyThreshold` with `cv::threshold`, and compare each pair of results with `cv::norm(a, b, cv::NORM_INF)`. Are they identical?
2. Time the double loop and `cv::threshold` with `cv::getTickCount`. How many times faster is the OpenCV function?
3. Try thresholds 64 and 192. Which parts of the painting appear and disappear?
4. Use `cv::THRESH_BINARY | cv::THRESH_OTSU` and print the value `cv::threshold` returns. Is it close to the hand-picked 128?

<a id="04_02"></a>
## 04_02 · Convolution

Code: [`04_02_convolution`](../../04_pixel_and_filtering/04_02_convolution/main.cpp)

Converts a gray image to floating point and filters it with three 3 × 3 masks through `cv::filter2D`: a mean filter, which blurs it, and the two Sobel masks, which respond to intensity changes in the horizontal and vertical directions and are the basis of the edge detection of chapter 8.

### Build and run

```bash
cmake --build vision_examples/build --target 04_02_convolution   # or: make, in the example folder
cd vision_examples/bin
./04_02_convolution                  # starry_night.png
./04_02_convolution my_photo.jpg     # any image, read in gray
```

Four windows open: *Original*, *Box Filter (Blur)*, *Sobel Y (Horizontal Edges)* and *Sobel X (Vertical Edges)*. Any key closes them.

### What to look at

```
=== Neighborhood Transformations (Spatial Filtering) ===
Image size: 1405x1120

Kernels applied:
1. Box filter (3x3 averaging) - Smoothing
2. Sobel Y - Horizontal edge detection
3. Sobel X - Vertical edge detection
```

- **At 3 × 3 the mean is barely visible.** It blurs, but the neighborhood is so small that you have to look at the fine details to see the difference. [04_05](#04_05) shows what happens when the mask grows.
- **The Sobel responses are signed.** The program shows `0.5 + 0.5·r`, so a uniform area comes out mid-gray, an intensity increase to the right (Sobel X) or downwards (Sobel Y) comes out bright, and a decrease comes out dark. Large responses show as white or black, because `cv::imshow` clips floating-point images to [0, 1].
- **Each mask sees a single orientation.** Sobel X responds to vertical edges (changes along the horizontal), and Sobel Y to horizontal ones. A diagonal edge shows up in both.

### How it works

The image is read in gray and converted to `CV_32F` in the range [0, 1] (`src.convertTo(src, CV_32F, 1.0 / 255.0)`), a signed type that can hold the negative responses. The three masks are applied with the same function:

```cpp
void cv::filter2D(cv::InputArray src, cv::OutputArray dst, int ddepth,
                  cv::InputArray kernel, cv::Point anchor = cv::Point(-1, -1),
                  double delta = 0, int borderType = cv::BORDER_DEFAULT);
```

- `ddepth`: depth of the output. With -1 the input depth is kept, but with negative coefficients, like those of Sobel, a signed type is needed: in unsigned 8 bits the negative responses would saturate to 0. That is why the example converts the image first and passes `src.depth()`, which is already `CV_32F`.
- `kernel`: the mask, floating point and single channel. The mean mask is divided by 9 so that it adds up to 1 and keeps the mean brightness.
- `anchor` and `delta`: the point of the mask placed over the pixel (by default, the center) and a value added to the result, useful to center signed responses on a mid gray. The example does that centering afterwards, with `convertTo(dst, CV_32F, 0.5, 0.5)`, which also scales.
- `borderType`: the border strategy, from the section *Smoothing as a convolution*. By default, reflection.

`cv::filter2D` applies the mask as written, without flipping it: it computes a correlation, not a strict convolution (the book's box *Convolution versus correlation*). That is why the Sobel masks are written with the sign one wants to see in the result: the right column positive in Sobel X and the bottom row positive in Sobel Y, because the *y* axis of the image points down. It is the same convention as `cv::Sobel`.

```
Sobel X          Sobel Y
-1  0  1         -1 -2 -1
-2  0  2          0  0  0
-1  0  1          1  2  1
```

The masks are declared with the **comma initializer**, which fills them row by row:

```cpp
cv::Mat kernel = (cv::Mat_<float>(3, 3) <<
  1, 1, 1,
  1, 1, 1,
  1, 1, 1);
return kernel / 9.0f;    // adds up to 1
```

`cv::Mat_<T>` fixes the element type in the declaration itself, which is what makes the mechanism possible: the `<<` operator writes the first coefficient and returns a helper object, and each comma, an overload of `operator,`, stores the next one. The parentheses are mandatory: without them, the commas would separate declarators and the overload would never apply. It is the canonical way to write a small matrix with literal coefficients.

### Things to try

1. Flip the Sobel masks with `cv::flip(kernel, kernel, -1)` before filtering. What changes in the windows, and what does not?
2. Remove the conversion to `CV_32F` and filter the 8-bit image with `ddepth = -1`. What is left of the negative responses?
3. Combine the two responses with `cv::magnitude(edges_x, edges_y, mag)`, which computes the square root of the sum of their squares, and show it. Which edges does it pick up that each mask alone missed?
4. Compare `edges_x` with the result of `cv::Sobel(src, dst, CV_32F, 1, 0, 3)` using `cv::norm`. Do they match?

<a id="04_03"></a>
## 04_03 · Logical operations

Code: [`04_03_bitwise_operations`](../../04_pixel_and_filtering/04_03_bitwise_operations/main.cpp)

Generates two 400 × 400 binary images, each with a white circle of radius 100, with the centers 40 pixels apart horizontally, and combines them with the four logical operations. It reads no image.

### Build and run

```bash
cmake --build vision_examples/build --target 04_03_bitwise_operations   # or: make, in the example folder
cd vision_examples/bin
./04_03_bitwise_operations
```

It takes no argument other than `--help`. Six windows open: *Circle 1*, *Circle 2*, *AND (Intersection)*, *OR (Union)*, *XOR (Difference)* and *NOT (Inverted)*. Any key closes them.

### What to look at

```
=== Logical (Bitwise) Operations ===
Created two overlapping circles (offset: 40px)
AND: Intersection of circles
OR: Union of circles
XOR: Symmetric difference (non-overlapping regions)
NOT: Inverted circle 1
```

- **AND and OR are the intersection and the union.** AND leaves white only the area where the circles overlap, and OR the whole silhouette of both together.
- **XOR is the union minus the intersection**: two crescents, the parts of each circle not shared with the other. It is the operation that marks where two binary images differ.
- **NOT has a single operand**: it inverts circle 1, which ends up black on a white background.

### How it works

Each circle is drawn on a black single-channel image (`cv::Mat::zeros(size, CV_8UC1)`) with `cv::circle` and the thickness `cv::FILLED`, which fills it. The pixels are therefore 0 or 255.

```cpp
void cv::bitwise_and(cv::InputArray src1, cv::InputArray src2,
                     cv::OutputArray dst, cv::InputArray mask = cv::noArray());
```

- `src1`, `src2`: images of the same size and type, processed channel by channel.
- `dst`: the result, of the same size and type.
- `mask`: optional single-channel mask. Only the pixels where it is not zero are computed. The rest of `dst` stays as it was, or zero if `dst` is created by the call.
- `cv::bitwise_or`, `cv::bitwise_xor` and `cv::bitwise_not` exist as well, the last one with a single operand.

The operations are **bitwise**. With images that only hold 0 and 255 (all eight bits at 0 or all at 1), operating bit by bit is the same as operating on logical values. With intermediate levels it is not: 200 AND 100 is 64, because they share a single bit.

### Things to try

1. Move the centers further apart, to 200 pixels or more. What is left of the AND? What does the XOR become?
2. Count the white pixels of each result with `cv::countNonZero`. Is the area of the OR the sum of the areas of the two circles minus that of the AND?
3. Use circle 2 as a mask to invert only that area of a photograph. The mask must have the size of the image, so crop the photograph to 400 × 400 first: `cv::bitwise_not(photo(cv::Rect(0, 0, 400, 400)), out, circle2)`. What is `out` outside the circle?
4. Replace one of the circles with a gray image with intermediate levels. Does it still make sense to read the AND as an intersection?

<a id="04_04"></a>
## 04_04 · Intensity transforms

Code: [`04_04_intensity_transforms`](../../04_pixel_and_filtering/04_04_intensity_transforms/main.cpp)

Reads a color image and applies three intensity curves (gamma, with exponents 0.45 and 2.2, the logarithmic curve and the negative) through a 256-entry look-up table. It ends by applying the same gamma two ways, evaluating the power on every value of the image and with the table, and compares the time and the result of both paths.

### Build and run

```bash
cmake --build vision_examples/build --target 04_04_intensity_transforms   # or: make, in the example folder
cd vision_examples/bin
./04_04_intensity_transforms                  # building_facade.png
./04_04_intensity_transforms my_photo.jpg     # any image, read in color
```

Five windows open: *Original*, *Gamma 0.45 (brighter)*, *Gamma 2.2 (darker)*, *Logarithmic* and *Negative*. Any key closes them.

### What to look at

```
=== Intensity Transforms Demo ===
Image loaded: 1448x1086 pixels

=== Cost of applying the same gamma ===
Pixel by pixel: 4717584 calls to std::pow, 69.9067 ms
Look-up table:  256 calls to std::pow, 0.640149 ms
Largest difference between both results: 0
```

- **The result is the same down to the last bit**: the largest difference between both paths is 0. The table approximates nothing, it stores exactly the 256 values the loop would compute over and over.
- **Values are counted, not pixels.** 4,717,584 is 1448 × 1086 × 3: the image is in color, and the loop evaluates `std::pow` once per channel. The table does it 256 times in total, and `cv::LUT` applies it to the three channels.
- **The times depend on the machine, the order of magnitude does not.** Over four runs, the loop took between 65 and 81 ms, and the table about 0.6 ms: more than a hundred times less.
- **0.45 brightens and 2.2 darkens.** With *r* in [0, 1], *r*^0.45 ≥ *r*: the mid-tones go up, and black and white do not move. With 2.2 the opposite happens.

### How it works

The table is built by sampling the curve at the 256 levels:

```cpp
cv::Mat buildLut(const std::function<double(double)> & curve)
{
  cv::Mat lut(1, Config::LEVELS, CV_8U);
  for (int i = 0; i < Config::LEVELS; i++) {
    const double r = i / (Config::LEVELS - 1.0);
    lut.at<uchar>(i) = cv::saturate_cast<uchar>(curve(r) * 255.0);
  }
  return lut;
}
```

Each level is normalized to [0, 1], the curve is evaluated and the result is scaled back to [0, 255], saturating with `cv::saturate_cast` in case the curve leaves the range. The curves are lambdas: `std::pow(r, 0.45)`, `std::pow(r, 2.2)`, `std::log1p(r) / std::log(2.0)` (divided by log 2 so that white stays white) and `1.0 - r`. The same `buildLut` serves all of them, because the cost of filling the table does not depend on the curve.

The table is applied with a single call:

```cpp
void cv::LUT(cv::InputArray src, cv::InputArray lut, cv::OutputArray dst);
```

- `src`: input image, 8-bit. It may have several channels.
- `lut`: the table, a 1 × 256 matrix with the output of each level. With one channel it applies to all of them, and with as many as `src`, each channel uses its own, which allows correcting a color cast.
- `dst`: the result, with the size and number of channels of `src` and the depth of `lut`.

The cost comparison (`compareCost`) walks each row with `per_pixel.ptr<uchar>(y)` and a flat index over `cols × channels` elements, and evaluates `std::pow` on each one. The times are measured with `cv::getTickCount` and `cv::getTickFrequency`, and the difference between both results with `cv::norm(per_pixel, with_lut, cv::NORM_INF)`, which gives the largest absolute value.

### Things to try

1. Build a three-channel table (`CV_8UC3`, 1 × 256) with a different gamma for each channel. Can a color cast be corrected this way?
2. In `compareCost`, replace the power with a more expensive function, for instance `std::pow` followed by `std::log1p`. Which of the two times changes?
3. Run it on a small image and on a large one. How does each time grow with the number of pixels?
4. Write the table of a linear contrast stretch between two levels *a* and *b*. What does `cv::saturate_cast` do with the values that fall outside [0, 255]?
5. Run it on `../../data/test_chart.png`, the book's test chart, and look at the shaded sphere (row 2, column 2 of the chart). Which gamma value shows the shadowed side best, and what happens then to the background gradient?

<a id="04_05"></a>
## 04_05 · Smoothing

Code: [`04_05_smoothing`](../../04_pixel_and_filtering/04_05_smoothing/main.cpp)

Runs the four smoothing filters of the chapter (mean, Gaussian, median and bilateral) with growing mask sizes, from 1 × 1 to 29 × 29, to show how the image degrades as the neighborhood widens. It ends with the most instructive comparison: the same salt-and-pepper noise treated with a Gaussian and with a median.

### Build and run

```bash
cmake --build vision_examples/build --target 04_05_smoothing   # or: make, in the example folder
cd vision_examples/bin
./04_05_smoothing                  # starry_night.png
./04_05_smoothing my_photo.jpg     # any image, read in color
```

The sequence runs in a single window, *Smoothing Demo*: the name of each filter for 1.5 s and then its 15 results (k = 1, 3, ..., 29), 100 ms each, with the mask size in green in the corner. At the end three more windows open, *Noisy (salt & pepper 5%)*, *Gaussian 5x5 on noisy (smudges remain)* and *Median 5x5 on noisy (noise removed)*, and they stay open until a key is pressed. A key pressed during the sequence skips to the next filter.

### What to look at

```
=== Smoothing Filters Demo ===
Image: ../../data/starry_night.png (1405x1120)
Press any key to skip to next filter...
  Homogeneous Blur (normalized box filter)...
  Gaussian Blur (weighted average)...
  Median Blur (good for salt-and-pepper noise)...
  Bilateral Filter (edge-preserving)...
  Noise comparison (salt-and-pepper, 5% of pixels)...
    PSNR against the original: noisy 18.2 dB, Gaussian 5x5 24.3 dB, median 5x5 24.6 dB
Demo completed. Press any key on an image window to exit.
```

- **The mean and the Gaussian blur at different rates.** With the same mask size, the mean weighs all neighbors equally and the Gaussian concentrates the weight at the center, so for the same k the Gaussian blurs less.
- **The median does not average, it picks.** Each pixel takes a value that already existed in its neighborhood, and the edges between regions are not smeared as with the mean.
- **The bilateral smooths uniform areas and respects contours**, because neighbors with a very different level hardly weigh.
- **Salt and pepper: the Gaussian spreads, the median discards.** The Gaussian spreads each corrupted pixel over its neighbors and leaves gray smudges where there were dots. The median removes them, because an extreme value never wins a median vote. The noise is generated with a fixed seed, so it is the same on every run.
- **The PSNR puts a number on it, and it sees less than the eye.** It measures how close an image is to the original, and the higher, the closer. The noisy one is at 18.2 dB and the two filters raise it almost the same, to 24.3 and 24.6 dB, although only the median has removed the dots. The reason is that the PSNR averages over all the pixels: the Gaussian leaves smudges but keeps more of the brushstrokes, and the median leaves no dots but erases more detail.

### How it works

Each filter is applied in a loop with `k = 1, 3, ..., 29`. The four calls share their structure:

```cpp
void cv::blur(cv::InputArray src, cv::OutputArray dst, cv::Size ksize);
void cv::GaussianBlur(cv::InputArray src, cv::OutputArray dst,
                      cv::Size ksize, double sigmaX, double sigmaY = 0);
void cv::medianBlur(cv::InputArray src, cv::OutputArray dst, int ksize);
void cv::bilateralFilter(cv::InputArray src, cv::OutputArray dst, int d,
                         double sigmaColor, double sigmaSpace);
```

- `ksize`, of `cv::blur`, `cv::GaussianBlur` and `cv::medianBlur`: the mask size. In `cv::GaussianBlur` and `cv::medianBlur` it must be odd, whereas `cv::blur` accepts even values but shifts the image by half a pixel. The example uses `cv::Size(k, k)` and `k`.
- `sigmaX`, `sigmaY`, of `cv::GaussianBlur`: the widths of the bell. With value 0 OpenCV derives them from the mask size, which is what the example does, and if only `sigmaX` is given the same value is used on both axes.
- `d`, `sigmaColor`, `sigmaSpace`, of `cv::bilateralFilter`: the diameter of the neighborhood and the two deviations, the range one and the spatial one, of the section *Bilateral filter*. The example uses `d = k`, `sigmaColor = 2k` and `sigmaSpace = k/2`. Raising `sigmaColor` lets increasingly different pixels mix, so the filter stops respecting the edges and looks more and more like the Gaussian.

With `k = 1` none of the four changes the image: it is the starting point of each sequence.

The final comparison (`demoNoiseComparison`) sets to white or black, in turn, as many pixels as 5 % of the total, at random positions generated with `cv::RNG(12345)`, and applies to that image `cv::GaussianBlur(noisy, gaussian_result, cv::Size(5, 5), 0)` and `cv::medianBlur(noisy, median_result, 5)`. The PSNR of the three images against the clean one is 10 log₁₀(R² / MSE), in decibels, where MSE is the mean squared error:

```cpp
double cv::PSNR(cv::InputArray src1, cv::InputArray src2, double R = 255.);
```

- `src1`, `src2`: two images of the same size and type. With color images, the error is averaged over the three channels as well.
- `R`: the highest value a pixel can take, 255 in 8-bit images, which is the default.

### Things to try

1. Raise `DELAY_BLUR` to 1000 to see each size calmly. From which mask size does each filter lose the fine details?
2. In the bilateral, fix `sigmaSpace` and try `sigmaColor` = 50, 150 and 300. Does it look more and more like the Gaussian?
3. Repeat the final comparison with Gaussian noise (`cv::randn`) instead of salt and pepper. Which of the two filters wins now?
4. Pass an even size, 4 × 4, to `cv::blur` and compare it with 3 × 3 and 5 × 5. Can you see the half-pixel shift?

<a id="04_06"></a>
## 04_06 · Sensor defects

Code: [`04_06_sensor_defects`](../../04_pixel_and_filtering/04_06_sensor_defects/main.cpp)

Adds to an aerial image the three typical defects of a sensor (banding, lost lines, and dead or hot pixels) and corrects them one by one. Since the program itself adds the defects, the original image is known and the error that is left can be measured.

### Build and run

```bash
cmake --build vision_examples/build --target 04_06_sensor_defects   # or: make, in the example folder
cd vision_examples/bin
./04_06_sensor_defects                  # aerial_view.png
./04_06_sensor_defects my_photo.jpg     # any image of 100 × 100 or more, read in color
```

Five windows open: the image with the three defects (*1. With the three defects*), the result of each correction (*2. Banding corrected*, *3. Lost lines rebuilt* and *4. Dead and hot pixels replaced*) and the healthy pixels each criterion marks (*Healthy pixels marked: one condition (left) and both (right)*). Any key closes them.

### What to look at

```
=== Sensor defects ===
Image: 1448x1086 pixels
Banding: columns 579 to 714, 14.0 % of the band saturated by the gain
Lost lines: 2 groups of 7 rows
Dead and hot pixels: 3838

Corrected: 197 columns (61 of them outside the band), 14 rows and 3429 pixels
Healthy pixels marked as dead or hot:
  far from the median:               189595 (12.1 % of the image)
  far from the median and saturated: 102
Mean error against the original: 1.60 levels outside the band, 7.41 inside
```

- **One condition is not enough to find the dead pixels.** Edges and fine details are also far from the median: with that criterion alone, 12.1 % of the image would be marked, all of it healthy. A dead or hot pixel is also at one end of the range in all three channels, and asking for both things leaves 102.
- **What saturates does not come back.** The gain of 1.55 takes 14 % of the values of the band to 255. Dividing by the gain returns them all to the same level, not to the one each had, and that is why the error inside is more than four times the one outside.
- **The banding correction also touches healthy columns**: 61, to the right of the band, where the content of the scene is brighter than its surroundings. To the method, a bright area and a column with more gain are the same thing. The threshold of 0.25 limits that damage, but does not remove it.
- **Of the 3838 dead and hot pixels, 3429 are replaced, counting the 102 healthy ones.** The rest have a neighborhood that looks like them, such as a black block on a shadow, or lie under another defect.

### How it works

Each defect is looked for where it leaves a trace: banding, in the mean of the columns; lost lines, in the mean of the rows; and dead pixels, in their neighborhood.

- **Banding (`correctBanding`).** The gain of each column is its mean divided by the median of the means around it. The radius of those surroundings is three times the width of the band: with a window narrower than the defect, the band itself would pass for the content of the scene and the gain would come out as 1. The column is divided by its gain only if it differs from 1 by more than 0.25.
- **Lost lines (`correctLines`).** A row is lost if its mean differs by more than 25 levels from the median of its surroundings. It is rebuilt by interpolating between the healthy row above and the one below, and the closer one weighs more: that is what `cv::addWeighted` computes, a weighted sum of two images.
- **Dead and hot pixels (`correctStuckPixels`).** The pixels replaced with the median of their neighborhood (the signature of `cv::medianBlur` is in [04_05](#04_05)) are those that differ from it by more than 40 levels in some channel and are saturated in all of them (≤ 2 or ≥ 253). Comparing a whole image with a number (`worst > 40`) gives a mask, white where the condition holds, and the two masks are joined with `&`. The window is 9 × 9 because the blocks are 4 × 4: they have to be a minority inside it for the median to come from the healthy pixels.

The gain is applied with the method that converts and scales at once:

```cpp
void cv::Mat::convertTo(cv::OutputArray m, int rtype,
                        double alpha = 1, double beta = 0) const;
```

- `m`: the output. Here it is the same region of the image (`bad.colRange(...)`), so it is modified in place.
- `rtype`: the output type. A negative value keeps the one of the input.
- `alpha`, `beta`: computes `alpha · pixel + beta`, rounds and **saturates**: in 8 bits, whatever goes beyond 255 stays at 255. The same thing happens to the sensor.

The order of the corrections matters. The lost lines are found by comparing means and the median mixes the values of a window, so both need the band to be corrected already.

### Things to try

1. Change the order: correct the dead pixels first and leave the banding for the end. How many are replaced, and what error is left inside the band?
2. Lower `BAND_GAIN` to 1.2. Is the band corrected? What happens to the healthy columns if you also lower `GAIN_TOLERANCE` to 0.1 to find it?
3. Change `STUCK_SIDE` to 1, the size of a real dead pixel, which also takes `MEDIAN_SIZE` to 3. How many healthy pixels are marked now with both conditions?
4. Raise `LINE_THICKNESS` up to 0.03. From what thickness does the interpolation show on the buildings?

---

[Guide index](README.md) · [Versión en español](../es/04_pixel_and_filtering.md)
