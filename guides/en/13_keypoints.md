# Chapter 13 · Keypoints

[Versión en español](../es/13_keypoints.md) · [Guide index](README.md)

Guide to the examples of chapter 13 of the book. Each section covers one example of the [`13_keypoints`](../../13_keypoints/) folder: what it does, how to run it, what output to expect, how it works and what to try next. The commands are written from the root of the repository, with the examples already configured as the [installation guide](installation.md) explains.

| Example | What it does | Book section |
|---------|--------------|--------------|
| [13_01](#13_01) | Computes the Harris response and marks the pixels above an adjustable threshold | *Harris detector* |
| [13_02](#13_02) | Detects corners with Shi-Tomasi or Harris, with the parameters on trackbars | *The Shi-Tomasi response* |
| [13_03](#13_03) | Detects SIFT keypoints with their scale and measures how many repeat when the image is shrunk | *Scale space: SIFT and SURF* |
| [13_04](#13_04) | Detects and describes ORB keypoints and shows their scale, orientation and spread over levels | *ORB* |
| [13_05](#13_05) | Matches ORB keypoints of two images and estimates with RANSAC the homography that aligns them | *Feature-based registration* |

<a id="13_01"></a>
## 13_01 · Harris detector

Code: [`13_01_harris_corners`](../../13_keypoints/13_01_harris_corners/main.cpp)

Computes the Harris response R at every pixel of a chessboard, normalizes it to [0, 255] and marks the pixels above a threshold set with a trackbar. It shows the response as an image and the marked pixels on it and on the original.

### Build and run

```bash
cmake --build vision_examples/build --target 13_01_harris_corners   # or: make, in the example folder
cd vision_examples/bin
./13_01_harris_corners                  # chess.png
./13_01_harris_corners my_photo.jpg     # any image, converted to gray
```

Four windows open. *Harris Corner Detector - Controls* holds the *Threshold* trackbar (0 to 255, starts at 120) over the original image. *Corner Response Map* is the normalized response, and *Detected Corners (on Response)* and *Detected Corners (on Original)* mark with a circle every pixel above the threshold. The last one carries the label `Pixels above threshold: N | Threshold: T`. Every move of the trackbar recomputes everything, and any key closes the windows.

### What to look at

```
Image loaded: 1254x1254 pixels

========================================
Harris Corner Detector
========================================
Parameters:
  Block size: 2
  Aperture size: 3
  K value: 0.04
========================================
Instructions:
  Adjust the threshold slider to control
  corner sensitivity:
  - Higher threshold → fewer, stronger corners
  - Lower threshold → more corners (may include noise)
========================================
Press any key to exit...
```

The console does not give the count, which goes on the window label: with the initial threshold of 120 on `chess.png`, `Pixels above threshold: 328 | Threshold: 120`.

- **What is counted are pixels, not corners.** The example thresholds the response but does not look for its local maxima, the step the book requires to go from the response to a list of corners. Each corner gives a cluster of marked pixels: the 328 form 115 clusters if those a few pixels apart are joined. As the threshold goes down, the clusters grow and the label rises much faster than the number of real corners.
- **The threshold is not on R but on normalized R.** `cv::NORM_MINMAX` takes the most negative value of R to 0 and the highest to 255. Edges give a negative R, so in *Corner Response Map* they come out darker than the background, and flat areas (R ≈ 0) land on an intermediate gray, around 104 with this image. With a threshold below that value almost the whole image is marked.
- **The same threshold means something else on another image.** Since the scale is set by the minimum and maximum of each image, 120 is "47 % of the way between the worst and the best response", not a value of R.
- **With 120, almost no mark falls on the corners of the squares.** They are on the letters, the numbers and the frame, whose black strokes have more contrast than two neighboring squares. The crossings of the board appear when the threshold goes down to between 110 and 106, just before the flat areas are marked as well.

### How it works

The image is converted to gray with `cv::cvtColor` and the response comes from a single call:

```cpp
void cv::cornerHarris(cv::InputArray src, cv::OutputArray dst,
                      int blockSize, int ksize, double k,
                      int borderType = cv::BORDER_DEFAULT);
```

- `src`: single-channel image, 8-bit or floating point.
- `dst`: a `CV_32F` matrix with the response R of **every** pixel. It is not a list of corners: it has to be thresholded and its local maxima found.
- `blockSize`: side of the window W over which the structure matrix is summed. The larger, the more context and the fewer corners, but more stable ones. Here, 2.
- `ksize`: aperture of the Sobel used to compute I<sub>x</sub> and I<sub>y</sub>. Here, 3.
- `k`: the empirical constant of the response R = det(M) − k·tr(M)², usually between 0.04 and 0.06. Here, 0.04.

Then `cv::normalize` with `cv::NORM_MINMAX` takes R to [0, 255] in floating point, `cv::convertScaleAbs` turns it into 8 bits for display, and a double loop walks the normalized image and draws a circle on every pixel whose value, truncated to an integer, exceeds the threshold. The trackbar is created with `cv::createTrackbar` and a callback (`cornerHarris_callback`) that receives the trackbar position and a pointer to the example's data.

### Things to try

1. Raise the threshold little by little up to 200. Which corners are left at the end? Then lower it from 120. At what value does the whole image fill with circles?
2. Add the search for local maxima: dilate the response with `cv::dilate` and keep only the pixels where the response equals its dilated version. How many corners are left now with each threshold?
3. Change `Config::BLOCK_SIZE` to 5 and `Config::K_VALUE` to `0.06`. Which corners disappear with the same threshold?
4. `cv::cornerHarris` is recomputed every time the trackbar moves, although it does not depend on the threshold. How would you take it out of the callback?
5. Run it on `../../data/test_chart.png`, the book's test chart, and compare the corners it finds on the chessboard (row 1, column 4 of the chart) with those of the rotated rectangles (row 3, column 4). Are the corners of the rectangles detected equally whatever their rotation?

<a id="13_02"></a>
## 13_02 · Shi-Tomasi detector

Code: [`13_02_shi_tomasi_corners`](../../13_keypoints/13_02_shi_tomasi_corners/main.cpp)

Detects corners with the Shi-Tomasi response, min(λ₁, λ₂), instead of the Harris one. Unlike [13_01](#13_01), the OpenCV function returns the list of corners directly, already sorted and spread out. The parameters are set with trackbars, and a key switches to the Harris response with the same function.

### Build and run

```bash
cmake --build vision_examples/build --target 13_02_shi_tomasi_corners   # or: make, in the example folder
cd vision_examples/bin
./13_02_shi_tomasi_corners                  # chess.png
./13_02_shi_tomasi_corners my_photo.jpg     # any image, converted to gray
```

A single window opens, *Shi-Tomasi Corner Detection*, with four trackbars:

- *Max Corners* (0 to 500, starts at 100): maximum number of corners.
- *Quality Level (x100)* (0 to 100, starts at 1): minimum quality, in hundredths. OpenCV requires a positive quality, so the bar's 0 is taken as 1.
- *Min Distance* (0 to 100, starts at 10): minimum separation, in pixels.
- *Block Size* (0 to 31, starts at 3): the program always takes it to an odd value greater than or equal to 1.

Each corner is marked with a green cross and a red circle, and the first 20 carry their rank. The `h` and `s` keys toggle between Shi-Tomasi and Harris (both do the same: switch to the other method), `r` restores the initial values and `ESC` closes the window.

### What to look at

```
Image loaded: 1254x1254 pixels

========================================
Shi-Tomasi Corner Detection Demo
========================================
Controls:
  Trackbars - Adjust detection parameters
  h/s       - Toggle Harris/Shi-Tomasi
  r         - Reset to defaults
  ESC       - Exit
----------------------------------------
Algorithm Steps:
  1. Compute image derivatives (Ix, Iy)
  2. Structure tensor M = block sum of [Ix², IxIy; IxIy, Iy²]
  3. Shi-Tomasi: R = min(λ₁, λ₂)
  4. Harris: R = det(M) - k·trace(M)²
  5. Non-maximum suppression
========================================

Shi-Tomasi - Detected 100 corners (quality=0.01, distance=10, block=3)
```

The last line is rewritten in place every time a parameter changes, and the window carries the same data in the labels `Corners: 100/100` and `Method: Shi-Tomasi`.

- **Exactly 100 come out because that is the limit.** With `maxCorners` = 100 the function returns the best 100 and drops the rest, even if they pass the minimum quality. What decides how many there are is the limit, not the threshold.
- **The numbers give the rank**, from best to worst response. The list already comes sorted from `cv::goodFeaturesToTrack`, without the example having to sort it.
- **The corners do not pile up.** None is closer than 10 pixels to another: that is what `minDistance` does, and what was missing in [13_01](#13_01), where a single corner gives several marked pixels.

### How it works

```cpp
void cv::goodFeaturesToTrack(cv::InputArray image, cv::OutputArray corners,
                             int maxCorners, double qualityLevel,
                             double minDistance,
                             cv::InputArray mask = cv::noArray(),
                             int blockSize = 3,
                             bool useHarrisDetector = false, double k = 0.04);
```

- `image`: the gray image.
- `corners`: here a **list** of points (`std::vector<cv::Point2f>`), already sorted from best to worst, not a response map.
- `maxCorners`: how many are returned at most. With 0 there is no limit.
- `qualityLevel`: minimum quality, as a **fraction** of that of the best corner of the image. With 0.01 the corners above one percent of the best are accepted, so the threshold adapts by itself to each image.
- `minDistance`: minimum separation between corners, in pixels. It is what keeps them all from piling up on the same detail.
- `mask`: optional region to search. The example passes `cv::Mat()`, the whole image.
- `blockSize`: side of the window over which the structure matrix is summed, as in [13_01](#13_01).
- `useHarrisDetector`: with `true` the Harris response and the `k` parameter are used, and with `false`, the Shi-Tomasi one.

Each trackbar has its callback, which stores the new value in the example's state (`ShiTomasiApp`) and calls `detectAndDrawCorners`, the function that detects, draws and writes the console line. Keys are read in a loop with `cv::waitKey(50)`.

### Things to try

1. Take *Max Corners* to 0, no limit. How many corners come out now with a quality of 0.01? And with 0.10?
2. Press `h` to switch to Harris with the same parameters. Do the chosen corners change, or only their order?
3. Raise *Min Distance* to 50. Which corners of the board are left unmarked, and why those?
4. Run it on `../../data/building_facade.png`. Where do the 100 best corners of a facade concentrate?

<a id="13_03"></a>
## 13_03 · SIFT keypoints and scale

Code: [`13_03_sift_features`](../../13_keypoints/13_03_sift_features/main.cpp)

Repeats the scale test of the book figure: detects the SIFT keypoints of the chessboard, shrinks the image with a trackbar, detects again and counts how many keypoints reappear less than four pixels from where they should be. A second trackbar sets the minimum diameter of the keypoints that are drawn and counted apart.

### Build and run

```bash
cmake --build vision_examples/build --target 13_03_sift_features   # or: make, in the example folder
cd vision_examples/bin
./13_03_sift_features                  # chess.png
./13_03_sift_features my_photo.jpg     # any image, converted to gray
```

Two windows open. *SIFT keypoints* is the original image with its keypoints and holds the two trackbars: *Scale %* (10 to 100, starts at 50), the size of the shrunk image, and *Min diameter* (0 to 64, starts at 16), the minimum diameter of the keypoints drawn. *SIFT on the shrunk image* is the shrunk image with its own. Each one carries a band at the top with its counts. The `r` key restores the initial values and `ESC` closes the windows.

### What to look at

```
Image loaded: 1254x1254 pixels

========================================
SIFT Keypoints and Scale
========================================
...
2488 keypoints, median diameter 5.7 px

[SIFT] scale  50 %: repeated 62.1 % of all, 79.4 % of diameter >= 16 px
```

The last line is rewritten every time a trackbar moves. The band of the first window reads `2488 keypoints, 436 with diameter >= 16 px`.

- **Small keypoints are lost and large ones hold.** Shrinking the image to half repeats 62.1 % of all the keypoints, but 79.4 % of those 16 pixels or more across. The median diameter is 5.7 pixels: of the half below it, only 41 % repeat.
- **Each keypoint carries its scale.** That is what makes it possible to tell the two groups apart, and what Harris cannot do: its corners have no size.
- **The large circles are not corners.** Look at where they fall: DoG extrema respond to blobs, and on a chessboard the blobs are the squares.

### How it works

The detector is built by a factory:

```cpp
cv::Ptr<cv::SIFT> cv::SIFT::create(int nfeatures = 0, int nOctaveLayers = 3,
                                   double contrastThreshold = 0.04,
                                   double edgeThreshold = 10,
                                   double sigma = 1.6);
```

- `nfeatures`: how many keypoints are kept, those with the highest response. With 0, the default, all of them are kept.
- `nOctaveLayers`, `sigma`: layers per octave in which DoG extrema are searched for, and σ of the Gaussian of the first layer.
- `contrastThreshold`: discards low-contrast extrema. The higher, the fewer keypoints.
- `edgeThreshold`: discards extrema lying on an edge, with the ratio of the eigenvalues of the Hessian. Unlike the previous one, the higher, the fewer are discarded.
- The return value, `cv::Ptr<cv::SIFT>`, shows that the detector is not built directly. The `create` factory returns a **reference-counted pointer**, the same mechanism by which two `cv::Mat` share their data. It is used like any pointer, `sift->detect(...)`, and destroys the object when no references to it are left, so there is no need to free it by hand.

The example uses all the defaults (`cv::SIFT::create()`) and only detects, without describing:

```cpp
void cv::Feature2D::detect(cv::InputArray image,
                           std::vector<cv::KeyPoint> & keypoints,
                           cv::InputArray mask = cv::noArray());
```

Each `cv::KeyPoint` stores the position (`pt`), the diameter in pixels (`size`), the orientation in degrees (`angle`) and the response (`response`). To see them, `cv::drawKeypoints` paints each keypoint on its image, and with the `cv::DrawMatchesFlags::DRAW_RICH_KEYPOINTS` option it draws it as in the book figure: a circle of its diameter and a radius marking its orientation.

The repeatability test, in the `update` function:

1. `cv::getRotationMatrix2D` with angle 0 and the trackbar factor gives the affine transform that shrinks the image around its center. `cv::warpAffine` applies it on a canvas of the same size, filled with the mean gray, so that the border adds no corners of its own.
2. SIFT detects again on the shrunk image.
3. `cv::invertAffineTransform` and `cv::transform` take the new keypoints back to the frame of the original image, and an original keypoint counts as repeated if one of them lies closer than 4 pixels (`Config::TOLERANCE_PX`).

### Things to try

1. Move *Scale %* to 25 and then to 10. How do the two percentages drop? Is there a factor from which the large keypoints are lost too?
2. Raise *Min diameter* to 32 and to 64. How many keypoints are left, and do they repeat better than those of 16?
3. Create the detector with `cv::SIFT::create(0, 3, 0.08)`. How many keypoints are lost, and what size are they?
4. Replace the reduction with a rotation (angle 30 and factor 1 in `cv::getRotationMatrix2D`). Do the keypoints repeat better or worse than when shrinking?

<a id="13_04"></a>
## 13_04 · Detection and description with ORB

Code: [`13_04_orb_features`](../../13_keypoints/13_04_orb_features/main.cpp)

Detects ORB keypoints on a facade and computes their binary descriptors in a single call. It draws each keypoint with its scale and orientation, and writes on the image how many there are, the size of their descriptor and how they spread over the pyramid levels. The number of keypoints and of levels are set with trackbars.

### Build and run

```bash
cmake --build vision_examples/build --target 13_04_orb_features   # or: make, in the example folder
cd vision_examples/bin
./13_04_orb_features                  # building_facade.png
./13_04_orb_features my_photo.jpg     # any image, converted to gray
```

A single window opens, *ORB Features*, with two trackbars: *Max Features* (10 to 2000, starts at 500) and *Pyramid Levels* (1 to 16). A semi-transparent panel at the top left sums up the detection and gives the keypoints of each level. The `i` key writes to the console the data and the first bytes of the descriptor of the first keypoint of each pyramid level, `r` restores the initial values and `ESC` closes the window.

### What to look at

```
Image loaded: 1448x1086 pixels

========================================
ORB Feature Detector Demo
========================================
...
========================================

[ORB] Features: 500 | Levels: 8 | Scale: 1.2
```

- **The keypoints spread over the 8 levels of the pyramid with a fixed quota.** The panel counts 109, 90, 75, 63, 52, 44, 36 and 31: each level gets 1.2 times fewer than the previous one, the same ratio as between their sizes, whatever the content of the image. Lower *Pyramid Levels* to 1 and compare: with a single level all the keypoints are at the original scale.
- **Exactly 500 keypoints come out**, the value of `nfeatures`. ORB detects more candidates and keeps, at each level, those with the highest Harris response until its quota is full. They are not, therefore, the 500 with the highest response of the whole pyramid.
- **The descriptor takes 32 bytes**, as the panel says: the 256 bits of rBRIEF packed eight at a time.

### How it works

```cpp
cv::Ptr<cv::ORB> cv::ORB::create(int nfeatures = 500,
                                 float scaleFactor = 1.2f,
                                 int nlevels = 8, int edgeThreshold = 31,
                                 int firstLevel = 0, int WTA_K = 2,
                                 cv::ORB::ScoreType scoreType = cv::ORB::HARRIS_SCORE,
                                 int patchSize = 31, int fastThreshold = 20);
```

- `nfeatures`: maximum number of keypoints kept. It is shared out among the levels, and each one keeps the best according to `scoreType`. It comes from the *Max Features* trackbar.
- `scaleFactor`, `nlevels`: ratio between pyramid levels and how many levels are built. They set the range of scales over which ORB still recognizes the same keypoint. `nlevels` comes from the *Pyramid Levels* trackbar.
- `edgeThreshold`, `patchSize`: margin discarded at the border of the image and side of the descriptor patch. They should match, because a patch sticking out of the image could not be computed.
- `WTA_K`: how many points are compared to produce each element of the descriptor. With 2, each comparison gives one bit.
- `scoreType`: how the FAST candidates are ranked, with the Harris response (`cv::ORB::HARRIS_SCORE`) or the FAST one.
- `fastThreshold`: the intensity difference the FAST detector requires.
- The return value is a `cv::Ptr<cv::ORB>`, the same kind of pointer that `cv::SIFT::create` returns in [13_03](#13_03).

The example creates a new detector every time a trackbar changes, with the other parameters at their defaults, and detects and describes in one pass:

```cpp
void cv::Feature2D::detectAndCompute(cv::InputArray image,
                                     cv::InputArray mask,
                                     std::vector<cv::KeyPoint> & keypoints,
                                     cv::OutputArray descriptors,
                                     bool useProvidedKeypoints = false);
```

- `image`, `mask`: the gray image and an optional region (`cv::Mat()`, all of it).
- `keypoints`: the keypoints. In ORB, `octave` is the pyramid level where each one was detected, which is what the panel counts.
- `descriptors`: one row per keypoint. For ORB it is a `CV_8U` matrix of 32 columns, the 256 bits of rBRIEF packed into bytes. That is why they are compared with the Hamming distance and not the Euclidean one.
- `useProvidedKeypoints`: with `true` it does not detect and only describes the keypoints passed to it.

Detecting and describing in a single call is more efficient than doing it separately, because both operations reuse the pyramid. The keypoints are drawn with `cv::drawKeypoints` and `DRAW_RICH_KEYPOINTS`, as in [13_03](#13_03).

### Things to try

1. Press `i`, which prints the first keypoint of each pyramid level. How does the level of a keypoint relate to its size?
2. Raise *Max Features* to 2000. Where do the new keypoints appear?
3. Change `Config::DEFAULT_FAST_THRESHOLD` to 50. Do 500 keypoints still come out?
4. Run it on `../../data/chess.png` and compare the keypoints with the SIFT ones of [13_03](#13_03). Do they fall on the corners or on the squares?
5. Run it on `../../data/test_chart.png`, the book's test chart, and look at the rotated rectangles (row 3, column 4 of the chart). How many keypoints does ORB put on each one, and does the orientation it assigns change with the rotation of the rectangle?

<a id="13_05"></a>
## 13_05 · Matching and RANSAC

Code: [`13_05_ransac_matching`](../../13_keypoints/13_05_ransac_matching/main.cpp)

Aligns two images of the same form, a blank reference and a photograph of the form already filled in: it detects ORB keypoints in both, matches them, keeps the best matches and estimates with RANSAC the homography that takes the photograph onto the reference. It chains almost everything earlier in the chapter and links with the registration of chapter 7.

### Build and run

```bash
cmake --build vision_examples/build --target 13_05_ransac_matching   # or: make, in the example folder
cd vision_examples/bin
./13_05_ransac_matching                                   # loan_form.png (reference) and loan_form_photo.jpg
./13_05_ransac_matching reference.jpg photo.jpg           # any pair: the second is aligned to the first
```

Five numbered windows open: the reference (1), the image being aligned (2), the matches kept (3), the aligned result (4) and the reference and the result side by side (5). Images wider than 800 pixels are shown at half size. Any key closes them.

The form is made up and the photograph is simulated: both images are drawn by computer, the second one with the perspective, the desk, the shadows and the noise of a photo. With a printout of `loan_form.png` and a phone you can take your own and pass it as the second argument.

### What to look at

```
========================================
RANSAC-based Image Alignment
========================================
Reading reference image: ../../data/loan_form.png
Reading image to align: ../../data/loan_form_photo.jpg

Reference image size: [1000 x 1300]
Input image size: [1000 x 1333]

Performing feature-based alignment...
========================================
Detected 500 features in image 1
Detected 500 features in image 2
Found 500 initial matches
Keeping top 75 matches (15%)

RANSAC Results:
  Inliers:  49 (65.3333%)
  Outliers: 26 (34.6667%)

Estimated Homography Matrix:
[1.621899998445639, 0.02890562495363476, -190.5915672298094;
 0.2914686225863393, 1.776715520162111, -550.2086846881015;
 0.0001094203138754811, 0.0001853036581368887, 1]

========================================
Press any key to exit...
========================================
```

Here image 1 is the photograph and image 2, the reference.

- **Every keypoint finds a partner.** `match` returns the closest descriptor of the other image for each of the 500, right or wrong: hence the 500 initial matches. The example sorts them by distance and keeps the best 15 %, 75.
- **Not even the best ones are all good.** Of those 75, RANSAC accepts 49 and rejects 26, more than a third. Fitted by least squares with all 75, the homography would carry the error of those 26.
- **The last row of the matrix is not (0, 0, 1).** Its first two values are small but not zero: the sheet is seen in perspective, and an affine transform would not be enough to align it. The last element is 1 because the homography is only defined up to a scale factor.
- **The output repeats exactly.** Three runs in a row gave the same matrix: OpenCV's RANSAC is random, but always starts from the same seed.

### How it works

The two images are converted to gray and processed with the same ORB detector of 500 keypoints and `detectAndCompute`, as in [13_04](#13_04). The matcher is created by name:

```cpp
cv::Ptr<cv::DescriptorMatcher> matcher =
    cv::DescriptorMatcher::create("BruteForce-Hamming");
matcher->match(descriptors_1, descriptors_2, matches, cv::Mat());
```

`"BruteForce-Hamming"` (or the constant `cv::DescriptorMatcher::BRUTEFORCE_HAMMING`) means that the matcher compares each descriptor with all those of the other image, which is what `cv::BFMatcher` does. For ORB the norm must be **Hamming**, because the descriptors are binary, and using the Euclidean one gives meaningless results. Each `cv::DMatch` carries the index of the keypoint in the first image (`queryIdx`), the one in the second (`trainIdx`) and their distance.

The example does not apply the ratio test: it sorts the correspondences by distance (`std::sort`, because `cv::DMatch` compares by distance) and keeps the best 15 % (`Config::GOOD_MATCH_PERCENT`), a cruder filter that leaves to RANSAC the job of telling the good ones apart. If fewer than 10 are left, it gives up. `cv::drawMatches` puts the two images side by side and joins each kept pair with a line: that is window 3.

The homography is estimated with:

```cpp
cv::Mat cv::findHomography(cv::InputArray srcPoints, cv::InputArray dstPoints,
                           int method = 0, double ransacReprojThreshold = 3,
                           cv::OutputArray mask = cv::noArray(),
                           const int maxIters = 2000,
                           const double confidence = 0.995);
```

- `srcPoints`, `dstPoints`: the correspondences, which here can be many more than four. That is the difference with `cv::getPerspectiveTransform` in [07_03](07_geometric_and_registration.md#07_03), which requires exactly four and takes them all as correct.
- `method`: with 0 it fits by least squares using every pair, and a few false matches are enough to ruin the estimate. With `cv::RANSAC` the algorithm of chapter 9 is applied.
- `ransacReprojThreshold`: the threshold T with which RANSAC counts the consensus, measured as a reprojection error in pixels. It decides which pair counts as an *inlier*: low values are stricter and keep fewer. Here, 3.
- `mask`: output mask marking which pairs turned out to be *inliers*. Counting them (`cv::countNonZero`) is the usual way to decide whether the alignment can be trusted, and it is what the example prints.
- `maxIters`, `confidence`: the maximum number of RANSAC iterations and the desired probability of having drawn at least one sample free of *outliers*. The example keeps the defaults.

With the estimated homography, `cv::warpPerspective` takes the photograph onto the reference, at the size of the latter, just as in the perspective correction of [07_03](07_geometric_and_registration.md#07_03). The difference is that there the four correspondences were fixed in the code, and here the algorithm finds them.

### Things to try

1. Change `Config::RANSAC_THRESHOLD` to `1.5` and `6.0`. How many *inliers* are left in each case, and does it show in window 5?
2. Pass `0` instead of `cv::RANSAC` to `cv::findHomography`. How far is the matrix from the RANSAC one, and what does the alignment look like?
3. Replace the 15 % with the ratio test: `knnMatch` with two neighbors and a pair only if its distance is below 0.75 times that of the second. How many pairs reach RANSAC, and how many does it accept?
4. Call `cv::setRNGSeed` with different values before `cv::findHomography`. Does the matrix change? Why?

---

[Guide index](README.md) · [Versión en español](../es/13_keypoints.md)
