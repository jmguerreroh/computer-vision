# Chapter 7 · Geometric transforms and registration

[Versión en español](../es/07_geometric_and_registration.md) · [Guide index](README.md)

Lab guide for chapter 7 of the book. Each section covers one example of the [`07_geometric_and_registration`](../../07_geometric_and_registration/) folder: what it does, how to run it, what output to expect, how it works and what to try next. The commands are written from the root of the repository, with the examples already configured as the [installation guide](installation.md) explains.

| Example | What it does | Book section |
|---------|--------------|--------------|
| [07_01](#07_01) | Translates, rotates, resizes and deforms an image with affine transforms | *Elementary transforms*, *Interpolation* |
| [07_02](#07_02) | Rectifies an oblique view of a chessboard with a homography and compares it with the affine attempt | *Homography* |

<a id="07_01"></a>
## 07_01 · Affine transforms

Code: [`07_01_affine_transforms`](../../07_geometric_and_registration/07_01_affine_transforms/main.cpp)

Applies to the same image a translation of (100, 100) pixels with the matrix written by hand, a rotation of −50° about the center with a scale factor of 0.6, a × 2 enlargement with two interpolations, a reduction to half size and a general affine deformation fixed by three point pairs, to which it then adds the same rotation.

### Build and run

```bash
cmake --build vision_examples/build --target 07_01_affine_transforms   # or: make, in the example folder
cd vision_examples/bin
./07_01_affine_transforms                  # starry_night.png
./07_01_affine_transforms my_photo.jpg     # any color image
```

Eight windows open: *Original*, *Translation*, *Rotation*, the two enlargements (*Resize x2 (INTER_LINEAR)* and *Resize x2 (INTER_CUBIC)*), the reduction (*Resize /2 (INTER_AREA)*), *Affine Warp (Deformation)* and *Warp + Rotate*. Any key closes them. Everything is computed at full resolution, but the copy sent to the screen is reduced until its long side is 800 pixels, so that the windows fit.

### What to look at

```
=== Geometric Transformations Demo ===
Image loaded: 1405x1120 pixels

=== Translation ===
Shifting image by (100, 100) pixels

=== Rotation ===
Rotating -50 degrees with 0.6x scale

=== Resize ===
Upscale x2 using INTER_LINEAR: 1405x1120 -> 2810x2240
Downscale /2 using INTER_AREA: 1405x1120 -> 702x560

=== Affine Warp (General Deformation) ===
Applying general affine transformation + rotation

Press any key to exit...
```

- **The output does not grow with the transformation.** The translation and the rotation return an image of the same size as the original: whatever leaves the canvas is lost, and whatever has no source (the top and left band of *Translation*, the frame around the rotated image in *Rotation*) is filled with black.
- **The negative angle turns clockwise.** In `cv::getRotationMatrix2D` a positive angle turns counterclockwise on screen, so −50° turns the image to the right.
- **The reduction truncates.** 1405 columns divided by 2 give 702, not 702.5: the explicit size is an integer, so the actual factor is slightly below 0.5.
- **The two enlargements are hard to tell apart on screen.** The 2810 × 2240 images are shown reduced to 800 pixels on the long side, and that reduction wipes out most of the difference between bilinear and bicubic interpolation. To see it, look at a crop at full size (exercise 3).

### How it works

The translation, the rotation and the deformation all end in the same call:

```cpp
void cv::warpAffine(cv::InputArray src, cv::OutputArray dst,
                    cv::InputArray M, cv::Size dsize,
                    int flags = cv::INTER_LINEAR,
                    int borderMode = cv::BORDER_CONSTANT,
                    const cv::Scalar & borderValue = cv::Scalar());
```

- `M`: the 2 × 3 matrix of the transformation. It is the homogeneous form of the book without its third row: in an affine transformation it is always (0, 0, 1), so OpenCV leaves it out. 3 × 3 matrices are kept for perspective ([07_02](#07_02)).
- `dsize`: size of the output image. It is not derived from the transformation, so if the result leaves the canvas, it is cropped. The example always passes `src.size()`.
- `flags`: the interpolation method, which is what decides the quality of the result. Here, `cv::INTER_LINEAR` in every call.
- `borderMode` and `borderValue`: what to put in the output pixels whose source falls outside the image. By default, a constant value of zero: the black of the borders.

The translation matrix is written by hand with the initializer list of `cv::Mat_`, which shows its structure:

```cpp
cv::Mat trans_mat = (cv::Mat_<float>(2, 3) <<
  1, 0, 100,
  0, 1, 100);
```

The rotation matrix is not written by hand, and the size changes do not even go through a matrix. Both have their own function:

```cpp
cv::Mat cv::getRotationMatrix2D(cv::Point2f center, double angle, double scale);
void cv::resize(cv::InputArray src, cv::OutputArray dst,
                cv::Size dsize, double fx = 0, double fy = 0,
                int interpolation = cv::INTER_LINEAR);
```

In `cv::getRotationMatrix2D`:

- `center` and `scale`: the center of rotation (here, that of the image) and the scale factor (0.6).
- `angle`: the angle in degrees. Its convention is the opposite of that of the rotation matrix in the book: positive turns counterclockwise on screen, because it builds the transpose of *R*, which amounts to turning by −θ.

In `cv::resize`:

- `dsize`, `fx` and `fy`: two ways of giving the destination, better not mixed. Either an empty `cv::Size()` and the factors are passed (the enlargement, `fx = fy = 2`), or the explicit size is passed and the factors are left at zero (the reduction, `cv::Size(src.cols / 2, src.rows / 2)`).
- `interpolation`: the example enlarges × 2 with `cv::INTER_LINEAR` and with `cv::INTER_CUBIC` to compare, and halves the size with `cv::INTER_AREA`, which averages the source pixels that fall into each destination pixel and is the one meant for shrinking.

The general deformation comes from `cv::getAffineTransform`, which derives the matrix from **three** point pairs, the same three that fix the six degrees of freedom of the model:

```cpp
cv::Mat cv::getAffineTransform(const cv::Point2f src[], const cv::Point2f dst[]);
```

The example sends three corners of the image (top left, top right and bottom left) to three interior points, and the fourth corner goes wherever the other three send it. Then it rotates the result with the same rotation matrix as before: two affine transformations in a row are still an affine one.

Two operations that use the same matrix are worth telling apart. `cv::warpAffine` transforms an **image** and needs to interpolate, because the destination pixels fall at fractional positions of the source. When what has to be transformed is a **list of points**, for example the detected corners of an object, there is nothing to interpolate: each point is just multiplied by the matrix, and `cv::transform` does that with the same 2 × 3 `M` (`cv::perspectiveTransform` is its counterpart for 3 × 3 ones). Example [07_02](#07_02) uses `cv::transform` to see where a corner ends up.

### Things to try

1. Pass `cv::BORDER_REFLECT` as `borderMode` in the translation. What fills the band that used to come out black?
2. Set `ROTATION_SCALE` to 1.0. Which part of the image is lost? How would you compute a `dsize` and a correction of the last column of `rot_mat` so that the rotated image fits whole?
3. Crop a 100 × 100 pixel region, enlarge it × 8 with `cv::INTER_NEAREST`, `cv::INTER_LINEAR` and `cv::INTER_CUBIC`, and show it with `cv::imshow` without going through `showFit`. Which one leaves blocks, and which one halos next to the edges?
4. Complete the deformation and rotation matrices with the row (0, 0, 1), multiply them and apply the product in a single call. Is the result the same as *Warp + Rotate*? In which order must they be multiplied?
5. Run it on `../../data/test_chart.png`, the book's test chart, and look at the chirps (row 4, column 3 of the chart), whose frequency grows along the tile, in the half-size reduction. From which point does aliasing appear with each interpolation?

<a id="07_02"></a>
## 07_02 · Perspective correction

Code: [`07_02_perspective_correction`](../../07_geometric_and_registration/07_02_perspective_correction/main.cpp)

Rectifies a photograph of a chessboard taken at a slant, so that its squares become square again. It pairs the four corners of the grid with those of a rectangle, obtains the homography and applies it. Then it tries the same with a three-point affine transformation and measures how far off it is at the fourth.

### Build and run

```bash
cmake --build vision_examples/build --target 07_02_perspective_correction   # or: make, in the example folder
cd vision_examples/bin
./07_02_perspective_correction                 # left12.jpg
./07_02_perspective_correction other.jpg       # another image: the corners in the code must be changed
```

The four corners are not picked with the mouse: they were measured once with `cv::findChessboardCorners` (see `14_01_camera_calibration`) and are written in the code for `left12.jpg`. With another image the program runs, but it rectifies the wrong quadrilateral. Three windows open: *Original with selected corners* (the quadrilateral in red, with the corners numbered 1 to 4), *Perspective corrected (4 points)* and *Affine attempt (3 points)*. Any key closes them.

### What to look at

```
=== Perspective Correction Demo ===
Image loaded: 640x480 pixels
The four corners are hardcoded for data/stereo_chessboard/left12.jpg; with another image they must be updated

=== Homography ===
[1.740210935100934, 0.1533600231339299, -408.2994779175301;
 0.1167602830215813, 2.062765347811754, -195.6980461670232;
 0.0002405664713552164, 0.0009730999364052913, 1]
Note the last row: it is not (0, 0, 1), so this transformation is not affine

=== Affine attempt (3 points) ===
Fourth corner lands at [372.796, 483.124] instead of [290, 464], an error of 84.9755 px

Press any key to exit...
```

- **The last row is not (0, 0, 1).** Its first two terms are small, but they are multiplied by coordinates of hundreds of pixels, so the third homogeneous coordinate changes from one point to another. That division, different for each pixel, is what lets parallel lines converge.
- **The last element is exactly 1.** The homography is defined up to a scale factor, and `cv::getPerspectiveTransform` fixes it this way. Eight unknowns remain for the eight equations of the four correspondences.
- **In the rectified view the squares are square.** The output is 290 × 464 pixels, 5 × 8 squares of 58 pixels, the same proportion as the inner grid of the board.
- **The affine transform misses the fourth point.** Fixed by three corners, the fourth one lands 84.9755 pixels from its place, even outside the output image. In *Affine attempt (3 points)* the board is still skewed and the squares are not square.

### How it works

The homography comes from four point pairs:

```cpp
cv::Mat cv::getPerspectiveTransform(cv::InputArray src, cv::InputArray dst,
                                    int solveMethod = cv::DECOMP_LU);
```

- `src`, `dst`: the four starting points and their four counterparts in the destination, in the same order (here, top left, top right, bottom right and bottom left). Four, not three, because the homography has eight degrees of freedom.
- `solveMethod`: how the linear system is solved. With four points the system is determined and there is nothing to fit.
- Returns the 3 × 3 matrix, of type `CV_64F`. If there are more than four correspondences, possibly with errors, the function is `cv::findHomography` with RANSAC, which `13_05_ransac_matching` uses.

The matrix is applied with:

```cpp
void cv::warpPerspective(cv::InputArray src, cv::OutputArray dst,
                         cv::InputArray M, cv::Size dsize,
                         int flags = cv::INTER_LINEAR,
                         int borderMode = cv::BORDER_CONSTANT,
                         const cv::Scalar & borderValue = cv::Scalar());
```

The parameters are those of `cv::warpAffine` ([07_01](#07_01)), with a 3 × 3 `M`. `dsize` is here the size of the destination rectangle (290 × 464), and it crops the output exactly to the board. Like `cv::warpAffine`, it walks the **output** pixels and looks up where each one comes from in the input (inverse mapping), interpolating the fractional positions.

For comparison, the example fits an affine transform with `cv::getAffineTransform` using corners 1, 2 and 4, and maps corner 3 with `cv::transform` to see where it falls. That gap is the perspective that an affine transform cannot represent.

### Things to try

1. Swap two consecutive corners in `GRID_CORNERS`. What happens to the rectified image?
2. Change `OUTPUT_HEIGHT` to `5 * CELL_SIZE`, so that the output is square. Are the squares still square? What does that say about the homography?
3. Move one of the corners by five pixels and compare the matrix and the rectified view with the original ones. Would the result change more if the quadrilateral were a single square?
4. Add a `cv::setMouseCallback` that collects four clicks and use them instead of `GRID_CORNERS`. Does `left01.jpg` rectify as well with corners marked by hand?

---

[Guide index](README.md) · [Versión en español](../es/07_geometric_and_registration.md)
