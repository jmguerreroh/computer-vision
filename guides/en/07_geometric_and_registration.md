# Chapter 7 · Geometric transforms and registration

[Versión en español](../es/07_geometric_and_registration.md) · [Guide index](README.md)

Guide to the examples of chapter 7 of the book. Each section covers one example of the [`07_geometric_and_registration`](../../07_geometric_and_registration/) folder: what it does, how to run it, what output to expect, how it works and what to try next. The commands are written from the root of the repository, with the examples already configured as the [installation guide](installation.md) explains.

| Example | What it does | Book section |
|---------|--------------|--------------|
| [07_01](#07_01) | Enlarges a crop and shrinks some rings with each interpolation method, and measures what each one does | *Interpolation* |
| [07_02](#07_02) | Translates, rotates and deforms an image with affine transforms | *Elementary transforms* |
| [07_03](#07_03) | Rectifies an oblique view of a chessboard with a homography and compares it with the affine attempt | *Homography* |

<a id="07_01"></a>
## 07_01 · Interpolation

Code: [`07_01_interpolation`](../../07_geometric_and_registration/07_01_interpolation/main.cpp)

Compares the interpolation methods of `cv::resize` in the two situations where they matter. First it enlarges a 34 × 34 pixel crop × 10 with nearest neighbor, bilinear and bicubic interpolation, and checks which one leaves the range of values of the crop. Then it shrinks the rings of the test chart to 1/8, copying one pixel of every 8 × 8 block and averaging the area, to see aliasing appear.

### Build and run

```bash
cmake --build vision_examples/build --target 07_01_interpolation   # or: make, in the example folder
cd vision_examples/bin
./07_01_interpolation                                # fruits.jpg and the rings of test_chart.png
./07_01_interpolation --x=20 --y=150                 # another region of the same photograph
./07_01_interpolation my_photo.jpg --x=200 --y=120   # a region of any color image
```

Three windows open: *Photo and crop*, with the crop marked in red; *Enlarged x10*, with the three enlargements, and *Shrunk to 1/8*, with the rings and their two reductions. Any key closes them.

### What to look at

```
Enlarging x10: 34x34 -> 340x340
                     min     max
  crop               0.0   235.0
  INTER_NEAREST      0.0   235.0
  INTER_LINEAR       0.1   233.7
  INTER_CUBIC      -25.7   243.7

Shrinking to 1/8: 248x248 -> 31x31
                    mean   sigma
  rings            127.0    90.1
  INTER_NEAREST    120.8    89.4
  INTER_AREA       127.0    16.5

Press any key to exit...
```

- **Only the cubic leaves the range.** The crop goes from 0 to 235, and the cubic returns values from −25.7 to 243.7. Nearest neighbor copies pixels and bilinear averages them with positive weights, so neither can give a value that is not between the original ones. The outer weights of the cubic are negative, and next to a high-contrast edge it goes too far: it is the overshoot of the book.
- **Each method leaves its own artifact.** In *Enlarged x10*, nearest neighbor leaves 10 × 10 blocks, bilinear blurs them, and the cubic gives sharper edges, with a dark halo around the glints. None of them adds detail: all three spread the same 1156 pixels.
- **Nearest neighbor makes up a drawing.** The rings of *Shrunk to 1/8* turn into a grid of disks that is not in the image, with the same contrast as the original (a deviation of 89.4 against 90.1). Nothing in the result warns that it is false.
- **Averaging the area avoids it.** With `cv::INTER_AREA` only the central rings are left, the ones that fit in 31 × 31 pixels. The rest melt into gray: the deviation drops to 16.5, and the mean, 127.0, is kept.

### How it works

Both parts use the same function:

```cpp
void cv::resize(cv::InputArray src, cv::OutputArray dst,
                cv::Size dsize, double fx = 0, double fy = 0,
                int interpolation = cv::INTER_LINEAR);
```

- `dsize`, `fx` and `fy`: two ways of giving the destination, better not mixed. Either an empty `cv::Size()` and the factors are passed (the enlargement, `fx = fy = 10`), or the explicit size is passed and the factors are left at zero (the reduction, 31 × 31).
- `interpolation`: the method. To enlarge, `cv::INTER_NEAREST`, `cv::INTER_LINEAR` or `cv::INTER_CUBIC`, which look at 1, 4 and 16 pixels. To shrink, `cv::INTER_AREA`, which averages all the source pixels that fall into each destination pixel.

The enlargement is computed **in floating point**. With an 8-bit image, `cv::resize` saturates the result to [0, 255] before returning it, and whatever the cubic gives below 0 would be lost without a trace. The example converts the crop to `CV_32F`, enlarges it, prints the minimum and the maximum, and only then goes back to `CV_8U` to show it. `printRange` calls `cv::minMaxLoc`, which works with a single channel: `reshape(1)` puts the three channels in one without copying the data, so the range is that of the three together.

The rings come from the test chart of the book with `cv::Rect(260, 4, 248, 248)`. Their frequency grows with the radius, so the same image has detail that fits in the new resolution, near the center, and detail that does not. The two reductions are enlarged × 8 with `cv::INTER_NEAREST` to see them: each pixel of the small image stays a flat square, and no other smoothing gets mixed with the result.

### Things to try

1. Move the crop to the banana skin (`--x=20 --y=150`), which is almost smooth. How far does the cubic leave the range now, and why?
2. Remove the conversion to `CV_32F` from `enlarge`. What minimum and maximum does the cubic print? Where have the missing values gone?
3. Add `cv::INTER_LINEAR` and `cv::INTER_CUBIC` to the list in `shrink`. Do they look more like nearest neighbor or like the area average? Relate it to how many pixels each one looks at.
4. Smooth the rings with an 8 × 8 `cv::blur` and then shrink them with `cv::INTER_NEAREST`. Does the grid of disks appear?

<a id="07_02"></a>
## 07_02 · Affine transforms

Code: [`07_02_affine_transforms`](../../07_geometric_and_registration/07_02_affine_transforms/main.cpp)

Applies to the same image a translation of (100, 100) pixels with the matrix written by hand, a rotation of −50° about the center with a scale factor of 0.6 and a general affine deformation fixed by three point pairs, to which it then adds the same rotation.

### Build and run

```bash
cmake --build vision_examples/build --target 07_02_affine_transforms   # or: make, in the example folder
cd vision_examples/bin
./07_02_affine_transforms                  # starry_night.png
./07_02_affine_transforms my_photo.jpg     # any color image
```

Five windows open: *Original*, *Translation*, *Rotation*, *Affine Warp (Deformation)* and *Warp + Rotate*. Any key closes them. Everything is computed at full resolution, but the copy sent to the screen is reduced until its long side is 800 pixels, so that the windows fit.

### What to look at

```
=== Geometric Transformations Demo ===
Image loaded: 1405x1120 pixels

=== Translation ===
Shifting image by (100, 100) pixels

=== Rotation ===
Rotating -50 degrees with 0.6x scale

=== Affine Warp (General Deformation) ===
Applying general affine transformation + rotation

Press any key to exit...
```

- **The output does not grow with the transformation.** The translation and the rotation return an image of the same size as the original: whatever leaves the canvas is lost, and whatever has no source (the top and left band of *Translation*, the frame around the rotated image in *Rotation*) is filled with black.
- **The negative angle turns clockwise.** In `cv::getRotationMatrix2D` a positive angle turns counterclockwise on screen, so −50° turns the image to the right.

### How it works

The translation, the rotation and the deformation all end in the same call:

```cpp
void cv::warpAffine(cv::InputArray src, cv::OutputArray dst,
                    cv::InputArray M, cv::Size dsize,
                    int flags = cv::INTER_LINEAR,
                    int borderMode = cv::BORDER_CONSTANT,
                    const cv::Scalar & borderValue = cv::Scalar());
```

- `M`: the 2 × 3 matrix of the transformation. It is the homogeneous form of the book without its third row: in an affine transformation it is always (0, 0, 1), so OpenCV leaves it out. 3 × 3 matrices are kept for perspective ([07_03](#07_03)).
- `dsize`: size of the output image. It is not derived from the transformation, so if the result leaves the canvas, it is cropped. The example always passes `src.size()`.
- `flags`: the interpolation method, which is what decides the quality of the result ([07_01](#07_01)). Here, `cv::INTER_LINEAR` in every call.
- `borderMode` and `borderValue`: what to put in the output pixels whose source falls outside the image. By default, a constant value of zero: the black of the borders.

The translation matrix is written by hand with the initializer list of `cv::Mat_`, which shows its structure:

```cpp
cv::Mat trans_mat = (cv::Mat_<float>(2, 3) <<
  1, 0, 100,
  0, 1, 100);
```

The rotation matrix is not written by hand, because it has its own function:

```cpp
cv::Mat cv::getRotationMatrix2D(cv::Point2f center, double angle, double scale);
```

- `center` and `scale`: the center of rotation (here, that of the image) and the scale factor (0.6).
- `angle`: the angle in degrees. Its convention is the opposite of that of the rotation matrix in the book: positive turns counterclockwise on screen, because it builds the transpose of *R*, which amounts to turning by −θ.

The general deformation comes from `cv::getAffineTransform`, which derives the matrix from **three** point pairs, the same three that fix the six degrees of freedom of the model:

```cpp
cv::Mat cv::getAffineTransform(const cv::Point2f src[], const cv::Point2f dst[]);
```

The example sends three corners of the image (top left, top right and bottom left) to three other points of the canvas, and the fourth corner goes wherever the other three send it. Then it rotates the result with the same rotation matrix as before: two affine transformations in a row are still an affine one.

Two operations that use the same matrix are worth telling apart. `cv::warpAffine` transforms an **image** and needs to interpolate, because the destination pixels fall at fractional positions of the source. When what has to be transformed is a **list of points**, for example the detected corners of an object, there is nothing to interpolate: each point is just multiplied by the matrix, and `cv::transform` does that with the same 2 × 3 `M` (`cv::perspectiveTransform` is its counterpart for 3 × 3 ones). Example [07_03](#07_03) uses `cv::transform` to see where a corner ends up.

### Things to try

1. Pass `cv::BORDER_REFLECT` as `borderMode` in the translation. What fills the band that used to come out black?
2. Set `ROTATION_SCALE` to 1.0. Which part of the image is lost? How would you compute a `dsize` and a correction of the last column of `rot_mat` so that the rotated image fits whole?
3. Complete the deformation and rotation matrices with the row (0, 0, 1), multiply them and apply the product in a single call. Is the result the same as *Warp + Rotate*? In which order must they be multiplied?

<a id="07_03"></a>
## 07_03 · Perspective correction

Code: [`07_03_perspective_correction`](../../07_geometric_and_registration/07_03_perspective_correction/main.cpp)

Rectifies a photograph of a chessboard taken at a slant, so that its squares become square again. It pairs the four corners of the grid with those of a rectangle, obtains the homography and applies it. Then it tries the same with a three-point affine transformation and measures how far off it is at the fourth.

### Build and run

```bash
cmake --build vision_examples/build --target 07_03_perspective_correction   # or: make, in the example folder
cd vision_examples/bin
./07_03_perspective_correction                 # left12.jpg
./07_03_perspective_correction other.jpg       # another image: the corners in the code must be changed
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
- **In the rectified view the squares are square.** The output is 290 × 464 pixels, 5 × 8 squares of 58 pixels, the same proportion as the inner grid of the board. Look closely and some edges bend a few pixels: that is the distortion of the lens, which no homography can remove and which is corrected in [14_01](14_camera_calibration.md#14_01).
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

The parameters are those of `cv::warpAffine` ([07_02](#07_02)), with a 3 × 3 `M`. `dsize` is here the size of the destination rectangle (290 × 464), and it crops the output exactly to the board. Like `cv::warpAffine`, it walks the **output** pixels and looks up where each one comes from in the input (inverse mapping), interpolating the fractional positions.

For comparison, the example fits an affine transform with `cv::getAffineTransform` using corners 1, 2 and 4, and maps corner 3 with `cv::transform` to see where it falls. That gap is the perspective that an affine transform cannot represent.

### Things to try

1. Swap two consecutive corners in `GRID_CORNERS`. What happens to the rectified image?
2. Change `OUTPUT_HEIGHT` to `5 * CELL_SIZE`, so that the output is square. Are the squares still square? What does that say about the homography?
3. Move one of the corners by five pixels and compare the matrix and the rectified view with the original ones. Would the result change more if the quadrilateral were a single square?
4. Add a `cv::setMouseCallback` that collects four clicks and use them instead of `GRID_CORNERS`. Does `left01.jpg` rectify as well with corners marked by hand?

---

[Guide index](README.md) · [Versión en español](../es/07_geometric_and_registration.md)
