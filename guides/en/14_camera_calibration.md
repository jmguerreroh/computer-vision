# Chapter 14 · Camera geometry and calibration

[Versión en español](../es/14_camera_calibration.md) · [Guide index](README.md)

Guide to the examples of chapter 14 of the book. Each section covers one example of the [`14_camera_calibration`](../../14_camera_calibration/) folder: what it does, how to run it, what output to expect, how it works and what to try next. The commands are written from the root of the repository, with the examples already configured as the [installation guide](installation.md) explains.

| Example | What it does | Book section |
|---------|--------------|--------------|
| [14_01](#14_01) | Calibrates a camera from 21 views of a chessboard, measures the error view by view, discards the bad ones and corrects the distortion | *Camera calibration* |
| [14_02](#14_02) | Estimates with PnP the pose of a ChArUco board from a saved calibration and validates it by reprojecting | *Pose estimation: the PnP problem* |
| [14_03](#14_03) | Calibrates a stereo pair, rectifies both images and measures how well their rows line up | *Stereo calibration and rectification* |

<a id="14_01"></a>
## 14_01 · Camera calibration

Code: [`14_01_camera_calibration`](../../14_camera_calibration/14_01_camera_calibration/main.cpp)

Runs the whole calibration process on the 21 images of `data/calibration_images`: it detects the corners of the chessboard, which has 24 × 17 inner corners and 15 mm squares, refines them, estimates the intrinsic matrix and the distortion coefficients, computes the reprojection error of each view, discards the ones above 1.5 px and calibrates again with the rest. It saves the result to a YAML file and ends by correcting the distortion in two ways, with `cv::undistort` and with precomputed maps for `cv::remap`, timing both.

### Build and run

```bash
cmake --build vision_examples/build --target 14_01_camera_calibration   # or: make, in the example folder
cd vision_examples/bin
./14_01_camera_calibration                                        # data/calibration_images/chessboard_*.png
./14_01_camera_calibration "my_photos/*.jpg" --out=my_camera.yml   # your own views of the board
```

The argument is a filename pattern (quoted, so that the shell does not expand it), and `--out` chooses where the calibration is written. It takes `=`, like every option of `cv::CommandLineParser`: with a space (`-o my_camera.yml`) the name is taken as the image pattern and the program answers `No calibration images found`. The default is `calibration.yml`, in the directory the program runs from: with the commands above, `vision_examples/bin/calibration.yml`. If you try your own board, change `chess_board_size` (inner corners, not squares) and `square_size` in the code.

The program does not wait for any key: it moves on by itself, with a 400 ms pause per image (a key shortens it), and ends after the last one. The *chessboard detection* window shows the corners detected in each view, at half size. *Distortion corrected with undistort()* shows the first view before and after `cv::undistort`, and *Distortion corrected with remap()* goes through every view corrected with `cv::remap`, with the axes of the board drawn over it.

### What to look at

```
[1/21] ../../data/calibration_images/chessboard_01.png
...
Calibrating...
Reprojection error = 1.86648
K =
[1195.5952, 0, 719.5;
 0, 1195.5952, 539.5;
 0, 0, 1]
dist_coeffs =
[-0.229509, 0.0722342, 0, 0, 0]

Reprojection error per view:
  [1] 0.317559 px
  [2] 0.331494 px
  [3] 1.7568 px   <-- discarded
  [4] 1.0268 px
  [5] 1.44562 px
  ...
  [13] 2.38564 px   <-- discarded
  [14] 5.28664 px   <-- discarded
  [15] 0.954877 px
  [16] 4.89965 px   <-- discarded
  ...
  [20] 2.60089 px   <-- discarded
  [21] 0.257919 px

Discarding 5 of 21 views above 1.5 px:
  reprojection error 1.86648 -> 0.594043 px
  fx 1195.6 -> 1203.13

Calibration written to calibration.yml
undistort time: 24.2241 ms
...
Average remap time: 2.47457 ms
```

Both times depend on the machine and change from one run to the next.

- **The global error hides what happens in each view.** An RMS of 1.87 px looks like a mediocre calibration, but most views stay around 0.3 px. Five views, the worst above 5 px, push the average up. Removing them brings the RMS down to 0.59 px and moves the focal length by almost 8 px: the bad views do not only inflate the error, they also bias the parameters.
- **The matrix K carries the mark of the flags.** `fx` and `fy` are equal and the principal point is exactly (719.5, 539.5), the center of a 1440 × 1080 image. The tangential coefficients and `k3` are 0. None of that has been estimated: the four calibration flags impose it (see *How it works*).
- **The printed K and coefficients come from the first calibration.** The ones saved to `calibration.yml` come from the second, without the discarded views (`views_used: 16`, `fx` of 1203.13).
- **`cv::remap` is about ten times faster than `cv::undistort`** in this run, because it does not recompute the correction maps for each image.

### How it works

For each image, the example looks for the board in the gray version:

```cpp
bool cv::findChessboardCorners(cv::InputArray image, cv::Size patternSize,
                               cv::OutputArray corners,
                               int flags = cv::CALIB_CB_ADAPTIVE_THRESH
                                         + cv::CALIB_CB_NORMALIZE_IMAGE);
```

- `patternSize`: the number of **inner** corners, not of squares. A board of 25 × 18 squares has 24 × 17 inner corners, and getting this wrong is the most common reason for the detection to fail without any error.
- `corners`: the corners already **ordered** by rows, which lets them be paired with the 3D points generated in the same order. `cv::drawChessboardCorners` draws them over the image joined by a colored polyline, and checking that this path is the expected one is the quick way to notice that `patternSize` is wrong.
- `flags`: `cv::CALIB_CB_ADAPTIVE_THRESH` thresholds by neighborhoods and copes with uneven lighting (chapter 10), `cv::CALIB_CB_NORMALIZE_IMAGE` equalizes before thresholding and `cv::CALIB_CB_FAST_CHECK` runs a quick test that rejects images without a board right away, which is useful on video. The example turns on all three.

The position the detector returns is refined to sub-pixel accuracy:

```cpp
void cv::cornerSubPix(cv::InputArray image, cv::InputOutputArray corners,
                      cv::Size winSize, cv::Size zeroZone,
                      cv::TermCriteria criteria);
```

- `winSize`: the half-size of the search window, (11, 11) in the example, so the window is 23 × 23 pixels. It must be smaller than half a square, or the window will cover two corners and the refinement will average them.
- `zeroZone`: the half-size of a central zone left out of the computation, to avoid singularities. With (-1, -1) nothing is left out.
- `criteria`: the stopping condition of the refinement, which is iterative. A `cv::TermCriteria` is built from three pieces: what is watched (`cv::TermCriteria::EPS | cv::TermCriteria::MAX_ITER` watches both the accuracy reached and the number of iterations), the maximum number of iterations and the displacement below which the corner is considered stable. In the example, 30 iterations and 0.001 px. The same type comes back in every OpenCV function that iterates until it converges.

With the correspondences of all the views gathered, the estimation is a single call:

```cpp
double cv::calibrateCamera(cv::InputArrayOfArrays objectPoints,
                           cv::InputArrayOfArrays imagePoints,
                           cv::Size imageSize,
                           cv::InputOutputArray cameraMatrix,
                           cv::InputOutputArray distCoeffs,
                           cv::OutputArrayOfArrays rvecs,
                           cv::OutputArrayOfArrays tvecs,
                           int flags = 0);
```

- `objectPoints`: a vector of vectors, with the 3D points of the pattern **repeated** for each view, (j · 15, i · 15, 0) in millimeters. It is always the same board, but the function expects one copy per image.
- `imagePoints`: the corners detected in each view, in pixels and in the same order.
- `cameraMatrix`, `distCoeffs`: inputs and outputs at the same time. If they are passed initialized and the matching flag is set, the estimation starts from them. The example initializes K to the identity, and not by chance: with `cv::CALIB_FIX_ASPECT_RATIO`, the `fx/fy` ratio that is kept is the one of the input matrix.
- `rvecs`, `tvecs`: the extrinsics of each view, with the rotation in Rodrigues form.
- The **return value** is the RMS reprojection error over all the views, in pixels. It is the first number to look at, although it is not enough on its own.

The flags are the way to **simplify the model** when there is not enough data to estimate all of it. The example turns on the four of the book's flags table:

| Flag | Imposes | Parameters saved |
|------|---------|------------------|
| `cv::CALIB_FIX_ASPECT_RATIO` | `fx = fy` | 1 |
| `cv::CALIB_FIX_PRINCIPAL_POINT` | `(cx, cy)` at the center | 2 |
| `cv::CALIB_ZERO_TANGENT_DIST` | `p1 = p2 = 0` | 2 |
| `cv::CALIB_FIX_K3` | `k3 = 0` | 1 |

Each one removes parameters and stabilizes the fit at the cost of imposing an assumption, which is why the focal length and principal point of the example differ from those in the text of the book, which estimates them freely.

The per-view error comes from projecting the 3D points of each view again with the pose estimated for it and comparing them with the detected corners:

```cpp
void cv::projectPoints(cv::InputArray objectPoints, cv::InputArray rvec,
                       cv::InputArray tvec, cv::InputArray cameraMatrix,
                       cv::InputArray distCoeffs, cv::OutputArray imagePoints);
```

- It is the full projection equation of the book, distortion included: given a 3D point and a pose, it tells which pixel it falls on.
- It has two uses and the chapter shows both: measuring the reprojection error, which is this, and drawing any 3D geometry over the image, which is what `cv::drawFrameAxes` does inside.

The distance between projected and detected corners comes from `cv::norm` with `cv::NORM_L2`, the square root of the sum of squares. Divided by the square root of the number of corners, it is the RMS error of the view. Views above 1.5 px are discarded and `cv::calibrateCamera` is called again with the rest.

The result is saved with `cv::FileStorage`, in the YAML format that OpenCV reads back with the same class. It is the kind of file [14_02](#14_02) reads, although that example brings the one of its own camera, because a calibration is only valid for the camera it was obtained with.

Last, the distortion correction, in two ways:

```cpp
void cv::undistort(cv::InputArray src, cv::OutputArray dst,
                   cv::InputArray cameraMatrix, cv::InputArray distCoeffs,
                   cv::InputArray newCameraMatrix = cv::noArray());

void cv::initUndistortRectifyMap(cv::InputArray cameraMatrix,
                                 cv::InputArray distCoeffs, cv::InputArray R,
                                 cv::InputArray newCameraMatrix, cv::Size size,
                                 int m1type, cv::OutputArray map1,
                                 cv::OutputArray map2);
```

`cv::undistort` is convenient, but it recomputes the correction maps on every call, so on video it repeats the same work for each frame. `cv::initUndistortRectifyMap` together with `cv::remap` split the two parts: the maps are computed **only once** and each frame is corrected with one interpolation. It is the right way in real time, and the same one used to rectify a stereo pair in [14_03](#14_03).

- `newCameraMatrix`, shared by both functions: lets you change the framing of the result. With `cv::getOptimalNewCameraMatrix` you choose between keeping every valid pixel, with black borders, or cropping until none is left. The example passes the same K.
- `R`, of `cv::initUndistortRectifyMap`: the rectification rotation. With an empty `cv::Mat()` the identity is used, which is what a single camera needs. The example passes it explicitly.
- `m1type`: the type of the maps. `CV_32FC1` gives two floating-point coordinate maps, one for x and one for y.

### Things to try

1. Remove the four flags from `flags` and run it again. How much do the focal length, the principal point and the reprojection error change?
2. Change `ERROR_THRESHOLD` to 1.0 and to 3.0. How many views are discarded in each case, and what happens to the focal length?
3. Set `chess_board_size` to 25 × 18, the number of squares. What messages does the program give?
4. Compute the new matrix with `cv::getOptimalNewCameraMatrix` and `alpha` equal to 0 and to 1, and pass it as `newCameraMatrix`. What changes in *Distortion corrected with remap()*?

<a id="14_02"></a>
## 14_02 · Pose estimation with ChArUco

Code: [`14_02_pose_estimation`](../../14_camera_calibration/14_02_pose_estimation/main.cpp)

Reads a calibration saved as YAML, detects a **ChArUco** board in an image and estimates the pose of the board with respect to the camera, the PnP problem. It then validates that pose by reprojecting the corners, checks that `cv::solvePnP` gives the same one and draws the recovered reference frame.

### Build and run

```bash
cmake --build vision_examples/build --target 14_02_pose_estimation   # or: make, in the example folder
cd vision_examples/bin
./14_02_pose_estimation                                # data/aruco/charuco_board.jpg with its calibration
./14_02_pose_estimation photo.jpg my_camera.yml        # another image and the calibration of its camera
```

It needs the `aruco` module of **opencv_contrib**. Up to OpenCV 4.6, the whole of `cv::aruco` lived there. Since 4.7, marker and ChArUco detection is in the core, inside `objdetect`, with new classes such as `cv::aruco::CharucoDetector`. The three functions of the example belong to the old API, which is only kept in opencv_contrib, so the example needs it with any version. On Ubuntu it is installed by the `libopencv-contrib-dev` package. In return, it builds with both versions, because the only thing that changes in it is how the dictionary and the board are created.

The second argument is the calibration file, with the keys `camera_matrix` and `distortion_coefficients`, the same ones [14_01](#14_01) writes. The geometry of the board (5 × 7 squares of 4 cm, 2 cm markers) is fixed in `Config`, and its dictionary (`DICT_6X6_250`) in `main`: for another board they have to be changed in the code.

Two windows open: *Original* and *Detected markers + corners + pose axes*, with the detected markers, the ChArUco corners and the three axes at the origin of the board (X in red, Y in green, Z in blue). Any key closes them.

### What to look at

```
=== ChArUco Pose Estimation (PnP) ===
K =
[452.5107221963767, 0, 317.7029731735328;
 0, 456.7670793514689, 277.7515591913599;
 0, 0, 1]
ArUco markers detected: 17
ChArUco corners interpolated: 24

Pose of the board in the camera frame:
  rvec (Rodrigues) = [-0.417863, -0.00866186, 0.163903]
  tvec (meters)    = [-0.0907479, -0.188701, 0.398912]
  Distance camera-board: 0.450527 m

R =
[0.9867550923144657, -0.1566730307879089, -0.04204698818228658;
 0.1602321133082744, 0.9009439341600614, 0.4032687656699379;
 -0.02529936078707734, -0.404664785870876, 0.9141150657438282]

Reprojection error of the pose: 0.209471 px
Same pose with cv::solvePnP: tvec = [-0.0907479, -0.188701, 0.398912]  (difference 0 m, rvec 0 rad)

Axes: X = red, Y = green, Z = blue
Press any key to exit...
```

- **The pose comes out in the units of the board.** The squares were declared in meters, so `tvec` is in meters: the origin of the board is 0.45 m away from the camera.
- **`rvec` and `tvec` are the pose of the board in the camera frame**, not that of the camera in the world. The columns of `R` are the axes of the board seen from the camera. The third one, the Z axis, has a positive z component: it points forward, away from the camera.
- **A pose always comes out, and the reprojection error tells whether it can be trusted.** Here, 0.21 px over 24 corners.
- **`cv::solvePnP` gives exactly the same pose** (difference 0), because `estimatePoseCharucoBoard` merely calls it.

### How it works

The example uses a ChArUco and not a chessboard because each marker carries its identifier: the corners are recognized one by one and the pose can be estimated even when part of the pattern is outside the image or covered. The flow has three steps:

1. `cv::aruco::detectMarkers` finds the markers and reads their identifiers (17 in the sample image).
2. `cv::aruco::interpolateCornersCharuco` uses the markers to locate the board corners lying between them (24). They are more accurate than the corners of the markers themselves.
3. `cv::aruco::estimatePoseCharucoBoard` pairs each corner with its 3D position on the board and solves PnP, which inside is a call to `cv::solvePnP`.

```cpp
bool cv::solvePnP(cv::InputArray objectPoints, cv::InputArray imagePoints,
                  cv::InputArray cameraMatrix, cv::InputArray distCoeffs,
                  cv::OutputArray rvec, cv::OutputArray tvec,
                  bool useExtrinsicGuess = false,
                  int flags = cv::SOLVEPNP_ITERATIVE);
```

- `objectPoints`, `imagePoints`: the 3D-2D correspondences. Their units rule: if the 3D points are in meters, `tvec` comes out in meters.
- `distCoeffs`: they must be passed. With a distorting lens, solving PnP on the uncorrected pixels biases the whole pose.
- `rvec`, `tvec`: the pose of the **object with respect to the camera**, with `rvec` in Rodrigues form. To get the pose of the camera in the world it has to be inverted. `cv::Rodrigues` turns `rvec` into the matrix `R` the example prints.
- `useExtrinsicGuess`: with `true` it starts from the values already in `rvec` and `tvec`. In tracking, starting from the pose of the previous frame speeds up convergence and stabilizes it.
- `flags`: the algorithm. `cv::SOLVEPNP_ITERATIVE`, the default, refines the pose non-linearly, `cv::SOLVEPNP_EPNP` is efficient with many points and `cv::SOLVEPNP_IPPE_SQUARE` is meant for the four corners of a square marker.

The validation uses `cv::projectPoints` and `cv::norm` just like the per-view error of [14_01](#14_01). Drawing the axes is another projection:

```cpp
void cv::drawFrameAxes(cv::InputOutputArray image,
                       cv::InputArray cameraMatrix,
                       cv::InputArray distCoeffs, cv::InputArray rvec,
                       cv::InputArray tvec, float length, int thickness = 3);
```

- `length`: the length of the axes, in the same units as the 3D points. Here 0.1, that is, 10 cm.

### Things to try

1. Pass as second argument the `calibration.yml` that [14_01](#14_01) writes. What distance comes out now, and why can it not be trusted?
2. Cover half of the board with a black rectangle (a filled `cv::rectangle`) before detecting. How many corners are left, and how much do the pose and the reprojection error change? Try each of the four halves: with some of them there are not enough corners left to compute the pose.
3. Solve PnP with `cv::SOLVEPNP_EPNP` and with `cv::SOLVEPNP_IPPE`. How far are the poses from the one the default method gives?
4. Invert the pose to get the position of the camera in the board frame (`-Rᵀ · tvec`). Does its norm match the distance the example prints?

<a id="14_03"></a>
## 14_03 · Stereo calibration and rectification

Code: [`14_03_stereo_calibration`](../../14_camera_calibration/14_03_stereo_calibration/main.cpp)

Calibrates the two cameras of a stereo pair with the 13 `left`/`right` pairs from the OpenCV samples kept in `data/`, estimates the transform between them with `cv::stereoCalibrate` and rectifies the pair with `cv::stereoRectify`. It then measures the gain: the mean vertical difference of the same board corner in both images, before and after rectifying.

### Build and run

```bash
cmake --build vision_examples/build --target 14_03_stereo_calibration   # or: make, in the example folder
cd vision_examples/bin
./14_03_stereo_calibration                                  # data/stereo_chessboard/left??.jpg and their right??.jpg
./14_03_stereo_calibration "my_pairs/left*.png" --out=my_pair.yml   # another pair
```

The argument is a filename pattern of the **left** images: each right one is found by replacing `left` with `right` in the name. The board has 9 × 6 inner corners (`BOARD_SIZE` in `Config`). The calibration is written to `stereo_calibration.yml` (or to whatever `--out=` says), in the directory the program runs from: with the commands above, `vision_examples/bin`. That is where example `15_03` of chapter 15 reads it with `--calib=stereo_calibration.yml`.

Two windows open with the first pair, side by side and crossed by the same horizontal lines: *Original pair (lines do NOT match)* and *Rectified pair (lines match)*. Any key closes them.

### What to look at

```
=== Stereo calibration and rectification ===
Usable pairs: 13
Reprojection error: left 0.408696 px, right 0.458634 px
Stereo reprojection error: 0.447771 px
Baseline |T| = 3.34493 square sides
Relative rotation: 0.311663 degrees
T = [-3.344247036525896, 0.04172118452011298, 0.05296020541248098]

Vertical mismatch of the same corner in both images (13 pairs):
  before rectifying: 12.8349 px
  after rectifying:  0.127494 px
That is what turns the disparity search into a 1D scan along
the row, which is what chapter 15 assumes.

Written to stereo_calibration.yml
Press any key to exit...
```

- **The baseline comes out in square sides.** The real size of the board in these images is not documented, so `SQUARE_SIZE` is 1 and every distance comes out in that unit. With the side measured in millimeters, they would come out in millimeters.
- **`T` is almost a pure shift along x**: the cameras sit side by side, with a relative rotation of barely 0.31°.
- **Rectifying brings the vertical difference from 12.83 down to 0.13 px.** Before, looking for the match of a pixel along its row would fail. After, the one-dimensional search that chapter 15 assumes is correct. Both numbers are averages over the same pairs used to calibrate: the book measures separately a pair it leaves out of the calibration.

### How it works

First it calibrates each camera on its own with `cv::calibrateCamera`, as in [14_01](#14_01) but without flags. A view is used only if the board is seen whole in both images of the pair. Then it estimates the relative pose:

```cpp
double cv::stereoCalibrate(cv::InputArrayOfArrays objectPoints,
                           cv::InputArrayOfArrays imagePoints1,
                           cv::InputArrayOfArrays imagePoints2,
                           cv::InputOutputArray cameraMatrix1,
                           cv::InputOutputArray distCoeffs1,
                           cv::InputOutputArray cameraMatrix2,
                           cv::InputOutputArray distCoeffs2,
                           cv::Size imageSize,
                           cv::OutputArray R, cv::OutputArray T,
                           cv::OutputArray E, cv::OutputArray F,
                           int flags = cv::CALIB_FIX_INTRINSIC);
```

- `imagePoints1`, `imagePoints2`: the corners seen by each camera, which must come from **simultaneous** captures, because what is estimated is the relation between what one sees and what the other sees at the same instant.
- `R`, `T`: the rotation and translation that take a point from the frame of the first camera to that of the second. The norm of `T` is the **baseline**. The example gets the angle of the rotation from the trace of `R`, with `acos((tr R - 1) / 2)`.
- `E`, `F`: the essential and fundamental matrices, which encode the epipolar geometry of the pair and are used in chapter 15.
- `cv::CALIB_FIX_INTRINSIC`: keeps the four input matrices as they are and estimates **only** the relative pose. It is the recommended choice when each camera has already been calibrated well on its own: fewer unknowns and a more stable result.
- It returns the RMS reprojection error over both cameras.

With `R` and `T`, the rectification:

```cpp
void cv::stereoRectify(cv::InputArray cameraMatrix1, cv::InputArray distCoeffs1,
                       cv::InputArray cameraMatrix2, cv::InputArray distCoeffs2,
                       cv::Size imageSize, cv::InputArray R, cv::InputArray T,
                       cv::OutputArray R1, cv::OutputArray R2,
                       cv::OutputArray P1, cv::OutputArray P2,
                       cv::OutputArray Q, int flags = cv::CALIB_ZERO_DISPARITY,
                       double alpha = -1);
```

- `R1`, `R2`, `P1`, `P2`: the rotations that turn each camera into a virtual one and the projection matrices of those virtual cameras. The function **does not touch the images**: it only computes the transform.
- `Q`: the matrix that later turns disparity into 3D coordinates.
- `cv::CALIB_ZERO_DISPARITY`: makes the principal points of both virtual cameras have the same pixel coordinates.
- `alpha`: how much of the original field is kept. With 0, which is what the example uses, it crops until no invalid pixel is left, and with 1 it keeps them all at the cost of black borders.

The rectification maps are built with the same `cv::initUndistortRectifyMap` of [14_01](#14_01), but now the rotation passed to it is not the identity but `R1` or `R2`, and the new camera matrix is `P1` or `P2`: the same interpolation corrects the distortion and rectifies, in a single `cv::remap` pass.

To measure the gain, the example relies on the board corners being in known correspondence: corner k of the left image is corner k of the right one. It detects the corners again in the rectified pairs and, over the pairs where it finds the whole board (here, all 13), averages `|y_left - y_right|` with the original corners and with the new ones.

### Things to try

1. Change `alpha` to 1 and to -1. What appears at the borders of the rectified pair?
2. Remove `cv::CALIB_FIX_INTRINSIC` so that `cv::stereoCalibrate` also refits the intrinsics. How much do the baseline and the stereo error change?
3. Calibrate with only four pairs (pattern `"../../data/stereo_chessboard/left1?.jpg"`, with the quotes). Does the vertical difference still drop to a tenth of a pixel?
4. Set `SQUARE_SIZE` to the real side of a square, if you know it or can estimate it. Which values of the YAML change and which do not?

---

[Guide index](README.md) · [Versión en español](../es/14_camera_calibration.md)
