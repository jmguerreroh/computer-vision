# Chapter 15 · 3D vision and point clouds

[Versión en español](../es/15_3d_and_point_clouds.md) · [Guide index](README.md)

Guide to the examples of chapter 15 of the book. Each section covers one example of the [`15_3d_and_point_clouds`](../../15_3d_and_point_clouds/) folder: what it does, how to run it, what output to expect, how it works and what to try next. The commands are written from the root of the repository, with the examples already configured as the [installation guide](installation.md) explains. The PCL examples (15_07 to 15_14) have no `Makefile`: they are built with the rest or, one by one, with their own `CMakeLists.txt`, as the [installation guide](installation.md#build) explains. Their windows are PCL (VTK) windows: the mouse drives them (left drag rotates, the wheel zooms, middle drag pans) and `q` or closing the window ends them.

| Example | What it does | Book section |
|---------|--------------|--------------|
| [15_01](#15_01) | Estimates the fundamental matrix of a pair and measures the epipolar constraint in pixels | *Epipolar geometry* |
| [15_02](#15_02) | Computes the disparity of a rectified pair with BM or SGBM, refines it with the WLS filter and compares it with the ground truth | *Dense algorithms and the disparity map* |
| [15_03](#15_03) | Turns the disparity into a PLY point cloud, with an assumed rig or with the calibration of 14_03 | *From disparity to point cloud* |
| [15_04](#15_04) | Reconstructs a scene from two frames of a single camera and measures the error, scale above all | *Structure from Motion* |
| [15_05](#15_05) | Estimates the trajectory of an RGB-D camera on a TUM sequence and compares it with the real one | *The visual odometry pipeline* |
| [15_06](#15_06) | Aligns two clouds with the ICP of OpenCV | *The ICP algorithm* |
| [15_07](#15_07) | Saves a cloud of five points as PCD, reads it back and walks through it in three ways | *Basic structures* |
| [15_08](#15_08) | Shows a cloud with `CloudViewer` and prints its bounding box and centroid | *Main modules* |
| [15_09](#15_09) | Goes through `PCLVisualizer` in seven modes: color, normals, primitives, two views and events | *Main modules* |
| [15_10](#15_10) | Applies a known transformation to a cloud and checks whether the PCL ICP recovers it | *The ICP algorithm* |
| [15_11](#15_11) | Fits a plane or a sphere with RANSAC to a cloud with outliers | *The 3D perception pipeline* |
| [15_12](#15_12) | Registers a sequence of five captures pairwise with non-linear ICP | *3D registration* |
| [15_13](#15_13) | Downsamples a real capture, removes the table plane and clusters the objects | *The 3D perception pipeline* |
| [15_14](#15_14) | Recognizes an object in a scene with SHOT descriptors and correspondence grouping | *With unknown correspondences* |

<a id="15_01"></a>
## 15_01 · Epipolar geometry

Code: [`15_01_epipolar_geometry`](../../15_3d_and_point_clouds/15_01_epipolar_geometry/main.cpp)

Matches two images with ORB and the ratio test of chapter 13, estimates the fundamental matrix with RANSAC and, instead of taking it for granted, measures the constraint: the distance from every inlier to its epipolar line, the algebraic residual, the mean tilt of the lines and where the two epipoles fall. Run it with the two pairs of the chapter, one unrectified and one rectified: the difference between the two outputs is what rectifying buys.

### Build and run

```bash
cmake --build vision_examples/build --target 15_01_epipolar_geometry   # or: make, in the example folder
cd vision_examples/bin
./15_01_epipolar_geometry                                            # books_left.jpeg and books_right.jpeg, unrectified
./15_01_epipolar_geometry ../../data/aloe_left.jpg ../../data/aloe_right.jpg  # the Aloe pair, rectified
```

One window opens with the two images side by side and about ten correspondences: each point has the color of the epipolar line its homologue draws on the other image. Any key closes it.

### What to look at

With the unrectified pair:

```
=== Epipolar geometry ===
Pair: ../../data/books_left.jpeg / ../../data/books_right.jpeg
Matches after the ratio test: 174
Inliers accepted by RANSAC: 77 of 174
F =
[5.470642168955007e-08, 1.780149386474235e-06, -0.0001918972987494401;
 1.57727088266207e-06, 2.455316953003617e-07, -0.004389561739465466;
 -0.0003721324800860348, 0.001535455063195023, 0.9999890993468921]
Singular values of F: 1, 7.28735e-06, 2.20546e-22  (s3/s1 = 2.20546e-22, so rank 2)
Mean distance point-to-epiline: 0.409118 px
Mean |x'^T F x|: 0.00124858
Mean tilt of the epipolar lines: 9.855 deg
Left epipole:  (2779.53, 22.3798)  OUTSIDE the image
Right epipole: (-899.387, 267.129)  OUTSIDE the image
...
```

With the Aloe pair:

```
Matches after the ratio test: 1153
Inliers accepted by RANSAC: 940 of 1153
F =
[3.82652816459322e-22, -4.199997313457518e-17, 2.658449203220947e-14;
 4.185303445305479e-17, -2.048149200098521e-18, 0.7071067811865476;
 -2.651125742590869e-14, -0.7071067811865476, 8.289451935238589e-13]
Singular values of F: 0.707107, 0.707107, 3.82653e-22  (s3/s1 = 5.41153e-22, so rank 2)
Mean distance point-to-epiline: 0.0182299 px
Mean |x'^T F x|: 0.0128905
Mean tilt of the epipolar lines: 1.0831e-12 deg
Left epipole:  (-1.6895e+16, 633.437)  OUTSIDE the image
Right epipole: (-1.68359e+16, 632.964)  OUTSIDE the image
```

- **Unrectified, the lines are tilted.** RANSAC accepts 77 of the 174 correspondences, which fall 0.41 px from their line, and the lines tilt 9.9° on average. Both epipoles lie outside the frame, the left one at x = 2780 and the right one at x = −899, on the direction of the baseline. These are the numbers of the figure in the book's *Epipolar geometry* section, which uses this same pair.
- **Rectified, the lines are rows.** The tilt drops to 10⁻¹² degrees and both epipoles go to x = −1.7 × 10¹⁶, that is, to infinity. F itself says so: only two non-zero terms are left, ±0.707, those of two cameras that differ by a horizontal translation.
- **The distance in pixels is the number to trust.** The algebraic residual |x'ᵀ F x| is ten times larger on the Aloe pair (0.0129) than on the other (0.00125), although there the points fall twenty times closer to their line. It has no units, which is why the program also prints the distance.
- **F has rank 2.** The third singular value is some twenty orders of magnitude below the first: `cv::findFundamentalMat` enforces the rank, and what is left is rounding noise.

### How it works

The matrix comes from `cv::findFundamentalMat`:

```cpp
cv::Mat cv::findFundamentalMat(cv::InputArray points1, cv::InputArray points2,
                               int method = cv::FM_RANSAC, double ransacReprojThreshold = 3.0,
                               double confidence = 0.99, cv::OutputArray mask = cv::noArray());
```

- `points1`, `points2`: the correspondences, in the same order.
- `method`: `cv::FM_8POINT` solves the linear system with all the correspondences, eight or more, and assumes they are all right, while `cv::FM_LMEDS` and `cv::FM_RANSAC` tolerate wrong matches. Real data needs one of the last two.
- `ransacReprojThreshold`: the distance in pixels to the epipolar line below which a correspondence is accepted. The example lowers it to 1 px.
- `confidence`: the probability of having sampled at least one clean hypothesis, which sets the number of iterations (0.99).
- `mask`: which correspondences turned out to be inliers. The example keeps only those for everything else.
- It returns F, defined up to a scale factor: multiplying it by any number does not change x'ᵀ F x = 0. The example divides it by its norm before printing it, so that the algebraic residual can be compared between pairs.

The lines come from `cv::computeCorrespondEpilines`:

```cpp
void cv::computeCorrespondEpilines(cv::InputArray points, int whichImage,
                                   cv::InputArray F, cv::OutputArray lines);
```

- `whichImage`: 1 if the points belong to the first image, 2 if they belong to the second. The lines it returns are in the **other** one.
- `lines`: each line as (a, b, c), normalized so that a² + b² = 1. The distance from a point (x, y) to its line is then simply |ax + by + c|.

The epipole is the null vector of F (the left one) or of Fᵀ (the right one), and the example takes it from the last row of Vᵀ in the singular value decomposition. The tilt of each line is folded into [0°, 90°], because a line is undirected: 158° and 22° are the same tilt.

### Things to try

1. Set `RANSAC_THRESHOLD` back to 3 px, the OpenCV default. How many more inliers does it accept and what happens to the mean distance?
2. Replace `cv::FM_RANSAC` by `cv::FM_8POINT`. How much worse is the mean distance on each pair, and why does it also happen on the Aloe one, which is rectified?
3. Take a pair of your own photos, turning the camera towards an object from one to the next. Where do the epipoles fall now?
4. Lower `NUM_FEATURES` to 500. How many correspondences are left, and does the mean tilt change much?

<a id="15_02"></a>
## 15_02 · Stereo disparity

Code: [`15_02_stereo_disparity`](../../15_3d_and_point_clouds/15_02_stereo_disparity/main.cpp)

Computes the disparity map of the Aloe pair with `cv::StereoBM` (the default) or with `cv::StereoSGBM`, computes it also in the opposite direction for the left-right check and refines the result with the WLS filter. Since the pair comes with ground-truth disparity, it measures the error before and after filtering. The filter lives in the `ximgproc` module of `opencv_contrib`, which on Ubuntu comes with the `libopencv-contrib-dev` package, and without it the example does not build.

### Build and run

```bash
cmake --build vision_examples/build --target 15_02_stereo_disparity   # or: make, in the example folder
cd vision_examples/bin
./15_02_stereo_disparity                                   # Aloe pair, BM at half resolution
./15_02_stereo_disparity --algorithm=sgbm                  # SGBM
./15_02_stereo_disparity --algorithm=sgbm --no-downscale   # SGBM at full resolution
./15_02_stereo_disparity --window_size=11 --max_disparity=128
```

Other options: `--wls_lambda` and `--wls_sigma` tune the filter, `--dst_path`, `--dst_raw_path` and `--dst_conf_path` save the filtered, raw and confidence maps, `--vis_mult` scales their display and `--no-display` opens no windows. The comparison with the ground truth (`--GT`) is only done with the Aloe pair: with other images it is skipped. Leave `--filter` at its default (`wls_conf`) to start with. With `wls_no_conf` the filter has no confidence map, and with BM the result gets worse (MSE 17.463 → 20.155 and bad pixels 18.3 → 30.5%).

Five windows open at half scale: the two views, the ground-truth disparity, the raw one and the filtered one. Any key closes them.

### What to look at

With BM (the default):

```
Matching time:  0.02s
Filtering time: 0.053s

MSE before filtering: 21.267
MSE after filtering:  15.067

Percent of bad pixels before filtering: 22.1
Percent of bad pixels after filtering:  22.4
```

With `--algorithm=sgbm`:

```
Matching time:  0.072s
Filtering time: 0.11s

MSE before filtering: 15.544
MSE after filtering:  10.104

Percent of bad pixels before filtering: 16.4
Percent of bad pixels after filtering:  16.6
```

And with `--algorithm=sgbm --no-downscale`, an MSE of 14.066 before and 8.5091 after, 14.2 % and 14.5 % of bad pixels, and 0.51 s of matching.

- **SGBM is better than BM, and slower.** Its raw map has an MSE of 15.5 against 21.3, for three to four times the matching time. The times depend on the machine.
- **The "raw" map has no left-right check.** `cv::ximgproc::createDisparityWLSFilter` turns off the left-right check and the speckle filter in the matcher it receives (it sets `disp12MaxDiff` to 1000000 and `speckleWindowSize` to 0), because the filter builds its own confidence from the two maps; without confidence, the SGBM branch turns them off by hand and in BM they are already off by default. That is why the raw map of this example covers more and has more large errors than the maps in the book, which do run the check.
- **WLS lowers the MSE, but not the percentage of bad pixels.** The MSE is dominated by the large errors, which the filter corrects by spreading the disparity of the reliable areas into the doubtful ones. The percentage counts how many pixels exceed a threshold, and that one does not improve: it even goes up a few tenths.
- **Full resolution improves a little more**, with seven times the matching time. That is why the example halves the views by default.

### How it works

Both algorithms are objects configured when created. For SGBM:

```cpp
static cv::Ptr<cv::StereoSGBM> cv::StereoSGBM::create(
    int minDisparity = 0, int numDisparities = 16, int blockSize = 3,
    int P1 = 0, int P2 = 0, int disp12MaxDiff = 0,
    int preFilterCap = 0, int uniquenessRatio = 0,
    int speckleWindowSize = 0, int speckleRange = 0,
    int mode = cv::StereoSGBM::MODE_SGBM);
```

- `minDisparity` and `numDisparities`: the range of disparities searched, and therefore of depths. `numDisparities` must be a multiple of 16. Too short, the near objects are not measured. Too long, the cost and the false matches multiply. The example uses `--max_disparity` (160), halved when it works at half resolution.
- `blockSize`: the side of the correlation window, odd (`--window_size`). By default, 3 in SGBM, 7 in BM at half resolution and 15 in BM at full resolution.
- `P1` and `P2`: the regularization penalties, for jumps of one disparity level and of more than one. The documentation recommends P1 = 8·c·b² and P2 = 32·c·b², with c the number of channels and b the `blockSize`, which is what the example sets for three channels (24·b² and 96·b²). P2 must be larger than P1: that way large jumps only happen where the evidence is strong.
- `uniquenessRatio`: the margin, in percent, by which the best cost must beat the second best to be accepted. Raising it leaves more holes and fewer errors.
- `speckleWindowSize` and `speckleRange`: remove small regions whose disparity disagrees with their surroundings.
- `disp12MaxDiff`: tolerance of the left-right check, which discards the pixels where the two disparities do not agree.
- `mode`: the example uses `cv::StereoSGBM::MODE_SGBM_3WAY`, faster than the default mode.

In `wls_conf` mode `uniquenessRatio` and both speckle parameters stay at zero, and `disp12MaxDiff` at 1000000, which disables the check: the confidence and the filtering are left to WLS. BM is created with `cv::StereoBM::create(numDisparities, blockSize)` and works on gray images. Both return the disparity as `CV_16S`, multiplied by 16 to keep the fractional part in an integer.

The WLS filter is created from the left matcher:

```cpp
cv::Ptr<cv::ximgproc::DisparityWLSFilter>
    cv::ximgproc::createDisparityWLSFilter(cv::Ptr<cv::StereoMatcher> matcher_left);

void DisparityWLSFilter::filter(cv::InputArray disparity_map_left, cv::InputArray left_view,
                                cv::OutputArray filtered_disparity_map,
                                cv::InputArray disparity_map_right);
```

- `setLambda()`: how much it smooths (`--wls_lambda`, 8000). High values fill more and flatten more.
- `setSigmaColor()`: how much it respects the edges of the color image (`--wls_sigma`, 1.5), between 0.8 and 2.0. It is the principle of the bilateral filter, applied to disparity instead of intensity.
- `left_view`: the left view at full resolution. Even if the disparities were computed at half resolution, the filter returns them at the resolution of the guide, respecting its edges.
- `disparity_map_right`: the disparity computed in the opposite direction, with the matcher that `cv::ximgproc::createRightMatcher()` returns. The filter uses it to know which pixels it cannot trust (`getConfidenceMap()`).

The numbers come from `cv::ximgproc::computeMSE` and `cv::ximgproc::computeBadPixelPercent`, which compare with the ground truth inside the region where the matcher can give a result (`getROI()`).

### Things to try

1. Try `--window_size` 5, 11 and 21 with BM, which does not accept less than 5. How do the MSE and the percentage of bad pixels of the raw map change?
2. Set `--wls_lambda` to 800 and 80000, and `--wls_sigma` to 0.8 and 2.0. Which areas of the filtered map change?
3. Save the confidence map with `--dst_conf_path=conf.png`. Where is the confidence lowest, and does it match the edges of the leaves?
4. Lower `--max_disparity` to 96 and then to 64. Which part of the scene is no longer measured, the near one or the far one?

<a id="15_03"></a>
## 15_03 · From disparity to point cloud

Code: [`15_03_stereo_to_pointcloud`](../../15_3d_and_point_clouds/15_03_stereo_to_pointcloud/main.cpp)

Computes the disparity with SGBM, reprojects it to 3D with `cv::reprojectImageTo3D` and saves a colored point cloud as PLY, which MeshLab or CloudCompare can open. With `--calib` it takes the `stereo_calibration.yml` written by [14_03](14_camera_calibration.md#14_03): with it the pair is rectified and the cloud comes out in the units of the calibration pattern. Without it, the reprojection matrix is built from an assumed rig.

### Build and run

```bash
cmake --build vision_examples/build --target 15_03_stereo_to_pointcloud   # or: make, in the example folder
cd vision_examples/bin
./15_03_stereo_to_pointcloud                     # Aloe pair, assumed rig
./14_03_stereo_calibration                       # writes stereo_calibration.yml
./15_03_stereo_to_pointcloud ../../data/stereo_chessboard/left01.jpg \
    ../../data/stereo_chessboard/right01.jpg \
    --calib=stereo_calibration.yml --maxz=200    # chessboard pair, calibrated
```

`--maxz` discards the points farther than that value, in the units of the reprojection matrix (10 by default), and `--out` changes the output file (`cloud.ply`, in the folder it runs from). Two windows open, the left image (rectified, if there is a calibration) and the disparity, brighter the nearer. Any key closes them.

### What to look at

Without calibration, on the Aloe pair:

```
=== Stereo Disparity to Point Cloud ===
Pair: 1282x1110
No --calib given: using an assumed rig (focal 800 px, baseline 0.06 m).
  Neither the scale nor the depth is reliable. Run 14_03_stereo_calibration and pass its
  stereo_calibration.yml with --calib to get a metric cloud.
Points written to cloud.ply: 1101129
Open it with MeshLab or CloudCompare to inspect the 3D shape.
```

With the calibration of 14_03 and the chessboard pair:

```
=== Stereo Disparity to Point Cloud ===
Pair: 640x480
Pair rectified with the maps of stereo_calibration.yml
Q read from stereo_calibration.yml
  focal   = 520.493 px
  baseline= 3.34493 (calibration units)
Points written to cloud.ply: 155266
```

And with that calibration applied to the Aloe pair:

```
Error: the calibration was computed on 640x480 images and this pair is 1282x1110.
They are different rigs, so the result would be meaningless. Use the pair you
calibrated with, or drop --calib to fall back to the assumed rig.
```

- **Without calibration, the scale is made up.** The 800 px focal length and the 6 cm baseline are assumed: a wrong baseline only changes the size, but a wrong focal length also stretches or flattens the cloud in depth.
- **With calibration, the cloud is in the units of the pattern.** 14_03 measures the baseline in square sides (it prints `Baseline |T| = 3.34493 square sides`), so the cloud comes out in square sides and `--maxz=200` means 200 squares. Had the pattern been measured in millimeters, it would come out in millimeters.
- **A calibration only fits its own rig.** The example compares the image size stored in the file with that of the pair and refuses to go on if they differ.
- **It is a big file**: one ASCII vertex per valid pixel, over a million lines (about 43 MB) with the Aloe pair.

### How it works

The reprojection is a single call:

```cpp
void cv::reprojectImageTo3D(cv::InputArray disparity, cv::OutputArray _3dImage,
                            cv::InputArray Q, bool handleMissingValues = false,
                            int ddepth = -1);
```

- `disparity`: the disparity map, in pixels. `cv::StereoSGBM` returns 16-bit integers multiplied by 16, so the example converts to `CV_32F` and divides by 16 before reprojecting.
- `_3dImage`: a three-channel image with (X, Y, Z) at every pixel.
- `Q`: the 4 × 4 reprojection matrix, which holds the focal length f, the baseline b and the principal point (c<sub>x</sub>, c<sub>y</sub>). With a calibration, it is the one `cv::stereoRectify` left in the file of 14_03. Without it, the example builds it with c<sub>x</sub> and c<sub>y</sub> at the image center, f = 800 and 1/b in the last row, with a positive sign: with −1/b the whole cloud would land behind the camera, mirrored.
- `handleMissingValues`: with `true`, the pixels without a match get a huge Z (10 000) instead of the negative one that their disparity of −1 would give. The example discards them, together with the pixels of non-positive disparity and those with |Z| above `--maxz`, before writing.

With `--calib`, the example reads from the file `Q`, the matrices of both cameras (`K1`, `D1`, `K2`, `D2`) and the rectification ones (`R1`, `R2`, `P1`, `P2`), checks the image size and rectifies the pair with `cv::initUndistortRectifyMap` and `cv::remap`, the same maps 14_03 applies. Without rectifying, searching the disparity along a row would make no sense. The focal length is read from Q(2,3) and the baseline is 1/Q(3,2).

The SGBM is minimal: window of 5, 160 disparities, P1 and P2 as recommended for three channels, `uniquenessRatio` 10 and a speckle filter of 100 pixels with range 2 ([15_02](#15_02) explores its parameters). The PLY is written by hand: a header with the number of vertices and their properties, and one `x y z r g b` line per point, with the color turned from BGR into RGB.

### Things to try

1. Open `cloud.ply` in MeshLab or CloudCompare. Change `FOCAL_PX` to 400 and to 1600: what happens to the shape of the cloud, and what to its size?
2. Pass the chessboard pair without `--calib`. How many points come out, and why can you no longer trust their distances?
3. Run the Aloe pair with `--maxz=1`. Which part of the scene disappears?
4. Set `handleMissingValues` to `false` and remove the `valid_mask` filter, and run it with `--maxz=100`. Which Z values show up in the PLY?

<a id="15_04"></a>
## 15_04 · Two-view reconstruction

Code: [`15_04_two_view_reconstruction`](../../15_3d_and_point_clouds/15_04_two_view_reconstruction/main.cpp)

Finds out how a single camera moved between two of its frames and, with that motion, places in 3D the points it sees in both. It is the core of structure from motion. The frames come from `freiburg1_desk`, a TUM sequence with the real motion of the camera and the depth of a sensor: the example uses them to measure how wrong it is and to show the one thing two images cannot tell, the scale.

### Build and run

```bash
cmake --build vision_examples/build --target 15_04_two_view_reconstruction   # or: make, in the example folder
cd vision_examples/bin
./15_04_two_view_reconstruction                       # the pair in data/tum_desk_pair
./15_04_two_view_reconstruction --features=1000       # with fewer points
./15_04_two_view_reconstruction --out=desk.ply        # another output file
```

There is nothing to download: the two frames, the depth of the first one and the two poses are in the repository. Other pairs of the same camera can be used, with their paths as arguments and with `--depth` (the depth of the first image) and `--gt` (the poses, in TUM format). The file names are time stamps, and with them the program looks for the pose of each image; if there is none within 0.02 s, it says so and does not measure the motion. The calibration is the one of that camera, the same that [15_05](#15_05) uses, so the result would be meaningless with photos from another one.

Two windows open: *Matches that agree with the motion*, with the two images and one out of four matches, and *Depth of the triangulated points*, with each point in the color of its depth. Any key closes them. The cloud is saved in color to `two_view_cloud.ply`, in the folder you run it from.

### What to look at

```
Matches after the ratio test: 531
RANSAC inliers: 373, in front of both cameras: 373
Reprojection error (RMS): 0.35 px
Length of the estimated translation: 1.000, with no unit
Rotation: 13.4 degrees, estimated with an error of 0.28 degrees
Direction of the translation: error of 3.1 degrees
Scale from the depth of 359 points: 1 unit = 0.265 m
Real distance between the two cameras: 0.254 m
Median depth error with that scale: 2.2 %
Saved two_view_cloud.ply with 373 points
```

- **The translation comes out with length 1, always.** A scene twice as large seen from twice as far gives the same two images, so only the direction of the motion comes out of them. This is the **scale ambiguity**, and neither more points nor a better camera fixes it.
- **One known distance is enough to fix the whole scene.** Here it is the depth of the sensor: 1 unit is 0.265 m. Since the translation has length 1, that number is also the estimated distance between the two cameras, and it can be compared with the real one, 0.254 m.
- **The rotation is estimated better than the translation**: an error of 0.28° against 3.1°. The camera moved 25 cm in front of a scene a little over a meter away, and a small error in the points changes the direction more than the rotation.
- **A low reprojection error does not prove that the reconstruction is right.** It says that the points and the motion are consistent with the images, not that they match reality: that is why the other measurements are needed.
- **In the depth window**, the points of the game controller and the books come out in red and those of the bases of the monitors, in blue. The legend gives the depth at the two ends of the color scale.

### How it works

**Match.** ORB with 3000 points in each image and the ratio test at 0.8 ([13_04](13_keypoints.md#13_04)).

**Remove the distortion.** Epipolar geometry assumes a pinhole model, and the lens of this camera does not follow it:

```cpp
void cv::undistortPoints(cv::InputArray src, cv::OutputArray dst,
                         cv::InputArray cameraMatrix, cv::InputArray distCoeffs,
                         cv::InputArray R = cv::noArray(), cv::InputArray P = cv::noArray());
```

- `src`, `dst`: the points, in pixels, and their position without distortion.
- `cameraMatrix`, `distCoeffs`: the calibration, K and the distortion coefficients.
- `P`: without it, the output is in normalized coordinates. The example passes K again to get pixels, and so the RANSAC threshold is in pixels too.

**Estimate the motion.** The essential matrix holds the rotation and the translation between the two cameras:

```cpp
cv::Mat cv::findEssentialMat(cv::InputArray points1, cv::InputArray points2,
                             cv::InputArray cameraMatrix, int method, double prob,
                             double threshold, cv::OutputArray mask);
int cv::recoverPose(cv::InputArray E, cv::InputArray points1, cv::InputArray points2,
                    cv::InputArray cameraMatrix, cv::OutputArray R, cv::OutputArray t,
                    cv::InputOutputArray mask = cv::noArray());
```

- `method`, `prob`, `threshold`: RANSAC, with a confidence of 0.999 and a distance of 1 pixel to the epipolar line.
- `mask`: the matches that respect the geometry. `recoverPose` takes it and removes the points that end up behind either camera.
- `R`, `t`: the motion, with the convention X₂ = R·X₁ + t. An essential matrix has four solutions, and `recoverPose` keeps the one that leaves the most points in front of both cameras. It returns how many there are.

**Triangulate.** Each pair of pixels defines two rays, and the point is where they cross:

```cpp
void cv::triangulatePoints(cv::InputArray projMatr1, cv::InputArray projMatr2,
                           cv::InputArray projPoints1, cv::InputArray projPoints2,
                           cv::OutputArray points4D);
```

- `projMatr1`, `projMatr2`: the projection matrices, K·[I | 0] and K·[R | t]. The first camera is the origin.
- `points4D`: a 4 × N matrix in homogeneous coordinates. Dividing by the fourth one gives (X, Y, Z).

**Measure.** The two poses of the motion capture give the real rotation and translation. Their quaternions are normalized before turning them into matrices: the file only keeps four decimals, and that rounding would distort so small a rotation error. The scale is the median of the ratio between the measured depth and the triangulated one, because the sensor fails on the outlines of the objects, which is where most points are. The depth is read at the original pixel, without correcting the distortion, because that is how it is registered to the color image.

### Things to try

1. Lower `--features` to 1000 and to 500. Which gets worse first, the rotation or the direction of the translation?
2. Download the full sequence (in the folder of [15_05](#15_05), `bash download_data.sh`) and try the pair `1305031456.127645` and `1305031456.627612`, with `--depth` and `--gt`. Only 142 of the 198 inliers are left in front of the cameras and the direction is wrong by 96°. Does the reprojection error warn about it? Which number would you use to detect the failure without knowing the truth?
3. Remove the call to `cv::undistortPoints` and use the original pixels. How many inliers are left, and how much does the rotation error grow?
4. Comment out the line that normalizes the quaternion. How much does the printed rotation error change?

<a id="15_05"></a>
## 15_05 · RGB-D visual odometry

Code: [`15_05_visual_odometry`](../../15_3d_and_point_clouds/15_05_visual_odometry/main.cpp)

Estimates the trajectory of a hand-held Kinect frame after frame, with the 3D-2D formulation of the book: ORB features, matching, 3D points from the previous frame's depth and the motion as a PnP problem with RANSAC. At the end it compares the trajectory with the one measured by a motion-capture system.

### Data

The sequence `freiburg1_desk` of the TUM RGB-D benchmark (Sturm, Engelhard, Endres, Burgard and Cremers, *A Benchmark for the Evaluation of RGB-D SLAM Systems*, IROS 2012), licensed CC BY 4.0: 23 s over a desk, 613 color and 595 depth images (596 of the color ones have a depth image close enough in time), and the camera pose from motion capture. It is about 350 MB and is not in the repository. Get it once:

```bash
cd 15_3d_and_point_clouds/15_05_visual_odometry
bash download_data.sh          # -> data/tum_rgbd/rgbd_dataset_freiburg1_desk
```

### Build and run

```bash
cmake --build vision_examples/build --target 15_05_visual_odometry   # or: make, in the example folder
cd vision_examples/bin
./15_05_visual_odometry                    # shows each frame with its inliers
./15_05_visual_odometry --no-view          # only the result
./15_05_visual_odometry --features=300     # fewer ORB features
./15_05_visual_odometry --frames=100       # only the first 100 frames
```

While it runs, the *Visual odometry (q to stop)* window shows each frame with its inliers: a green line from the position in the previous frame and a red dot in the current one. `q` or Esc stop the sequence. At the end *Trajectory from above (any key to quit)* opens, with both trajectories seen from above, the real one in green and the estimate in red. Any key closes it.

### What to look at

```
596 frames, 0 without a motion estimate; 477 PnP inliers per frame on average (min 77)
Path length (ground truth): 9.31 m
ATE: RMSE 0.090 m, worst 0.190 m (1.0 % of the path)
```

- **ATE** (absolute trajectory error): the estimate is first aligned with the ground truth by the best rigid transform (the Kabsch solution of the same chapter: an RGB-D camera is metric, so no scale), and then the RMSE of the positions is taken.
- The **minimum** number of inliers tells where the sequence is hard: fast turns blur the image and leave fewer good matches.
- Nothing corrects the drift here: there is no bundle adjustment and no loop closure. The final drawing shows where the two trajectories separate.

### How it works

1. `knnMatch` and the ratio test (chapter 13) pair ORB descriptors.
2. Each matched keypoint of the previous frame becomes a 3D point: `cv::undistortPoints` gives its normalized coordinates and the depth image its distance.
3. `cv::solvePnPRansac` finds the motion that projects those 3D points onto the current keypoints, and `cv::solvePnPRefineLM` polishes it with the inliers.
4. PnP returns the previous camera seen from the current one, so its inverse is composed on the right of the pose: `pose = pose * T.inv()`.

The central function is the pose estimation of chapter 14, with the scene in the role of the chessboard:

```cpp
bool cv::solvePnPRansac(cv::InputArray objectPoints, cv::InputArray imagePoints,
                        cv::InputArray cameraMatrix, cv::InputArray distCoeffs,
                        cv::OutputArray rvec, cv::OutputArray tvec,
                        bool useExtrinsicGuess = false, int iterationsCount = 100,
                        float reprojectionError = 8.0, double confidence = 0.99,
                        cv::OutputArray inliers = cv::noArray(),
                        int flags = cv::SOLVEPNP_ITERATIVE);
```

- `objectPoints` and `imagePoints`: the 3D points of the previous frame and their positions in the current one.
- `cameraMatrix` and `distCoeffs`: the calibration TUM publishes for the freiburg1 Kinect.
- `iterationsCount`, `reprojectionError` and `confidence`: the example uses 300 hypotheses, 3 px and 0.99.
- `inliers`: the indices of the correspondences that fit. With fewer than 8, the frame counts as without an estimate and the pose does not move.
- `flags`: `cv::SOLVEPNP_EPNP`, fast for each hypothesis.
- `rvec` and `tvec`: outputs, the rotation (in Rodrigues form) and the translation that take the points from the previous frame to the current one. The function returns whether it found a solution.

Details of the sequence: the depth of freiburg1 is already registered to the color, so pixel (u, v) has its depth at the same (u, v), stored in units of 1/5000 m. Only depths between 0.1 and 4 m are used, the ratio of the test is 0.8, and color, depth and ground-truth pose are paired by time stamp with a tolerance of 20 ms.

### Things to try

1. Run with `--features=200`, `500` and `2000`. How do the time, the inliers and the ATE change?
2. Estimate the motion every 2 or 3 frames instead of every frame (skip frames). Is the drift smaller or larger, and why?
3. Replace PnP by the 3D-3D formulation: depth in both frames and the rigid transform between the two point sets. Compare the ATE.
4. Download another TUM sequence (`freiburg1_xyz`, `freiburg1_room`) and pass its folder as the argument. Which one is hardest?

<a id="15_06"></a>
## 15_06 · ICP with OpenCV

Code: [`15_06_opencv_icp`](../../15_3d_and_point_clouds/15_06_opencv_icp/main.cpp)

Aligns two PLY clouds with the ICP implementation of the `surface_matching` module of OpenCV and shows the before and after with `cv::viz`. Both modules are in `opencv_contrib`, which on Ubuntu comes with the `libopencv-contrib-dev` package. The default clouds are those of the parasaurolophus, the object of the ICP figures of the book, but here the target cloud is just the source one translated.

### Build and run

```bash
cmake --build vision_examples/build --target 15_06_opencv_icp   # or: make, in the example folder
cd vision_examples/bin
./15_06_opencv_icp                          # parasaurolophus_source.ply onto parasaurolophus_target.ply
./15_06_opencv_icp source.ply target.ply    # PLY with normals and no faces
```

Two 3D windows open one after the other, *Before ICP* and *After ICP*, with the source in red and the target in green. Each one is closed by closing the window or with `q`. The aligned cloud is saved as `parasaurolophus_aligned_output.ply`, in the folder it runs from.

### What to look at

```
Loading point clouds...
Source: 6700 points
Target: 6700 points
...
Configuring ICP...
  Max iterations: 100
  Tolerance: 0.005
  Rejection scale: 2.5
  Pyramid levels: 8

Running ICP...

=== ICP Results ===
Elapsed time: 0.415796 seconds
Residual error: 1.95955e-06

Transformation matrix (4x4):
  [    1.0000    0.0000    0.0000  100.0000 ]
  [   -0.0000    1.0000   -0.0000 -100.0000 ]
  [   -0.0000    0.0000    1.0000 -300.0000 ]
  [    0.0000    0.0000    0.0000    1.0000 ]

Translation: [100.0000, -100.0000, -300.0000]
```

- **The transformation is a pure translation**, (100, −100, −300), and ICP recovers it exactly, with the identity rotation and a residual of 2 × 10⁻⁶.
- **This is not the experiment of the book figure.** There the target cloud is rotated 45° and ICP without initialization fails. Here there is no rotation, and the eight-level pyramid is enough to bridge the translation.

### How it works

ICP is an object configured when created and launched with `registerModelToScene`:

```cpp
cv::ppf_match_3d::ICP icp(int iterations, float tolerance = 0.05f,
                          float rejectionScale = 2.5f, int numLevels = 6);

int ICP::registerModelToScene(const cv::Mat & srcPC, const cv::Mat & dstPC,
                              double & residual, cv::Matx44d & pose);
```

- `iterations`: cap on the iterations (100). The algorithm usually stops earlier because of `tolerance`.
- `tolerance`: minimum relative improvement between iterations to go on (0.005). It is the stopping criterion of the algorithm.
- `rejectionScale`: the rejection of correspondences, in standard deviations of the distance (2.5). With 2.5, the correspondences that exceed the median distance by more than two and a half deviations are discarded.
- `numLevels`: levels of the downsampling pyramid (8). The algorithm first aligns heavily reduced versions of the clouds and then refines, a way of giving itself the rough initialization ICP needs.
- `srcPC` and `dstPC`: N × 6 matrices with the coordinates and the normals. Without normals the function does not work, so `cv::ppf_match_3d::loadPLYSimple` reads them with its second argument set to 1.
- `residual` and `pose`: outputs, the final error and the accumulated 4 × 4 transformation, in a `cv::Matx44d`, the fixed-size matrix OpenCV uses when the dimensions are known at compile time.
- It returns 0 if it succeeds.

The example applies the pose with `cv::ppf_match_3d::transformPCPose` and saves the result with `cv::ppf_match_3d::writePLY`.

### Things to try

1. Rotate the target cloud 45° about Z with `transformPCPose` before aligning. Does ICP recover the rotation?
2. Set `numLevels` to 1 with that rotated cloud. Does the result change?
3. Pass the same cloud as source and target. Which pose does it return? The residual, `1e+10`, is not an error: it is the value OpenCV starts from, and with nothing to correct it is never updated.
4. Lower `rejectionScale` to 1. What happens to the residual with the default clouds?

<a id="15_07"></a>
## 15_07 · Writing and reading clouds as PCD

Code: [`15_07_pcl_io`](../../15_3d_and_point_clouds/15_07_pcl_io/main.cpp)

The simplest PCL example. It creates a cloud of five points with pseudo-random coordinates in [0, 1024), saves it as ASCII PCD, reads it back from the file and walks through its points in the three ways `pcl::PointCloud` allows: a range-based loop, iterators and indices.

### Build and run

```bash
cmake --build vision_examples/build --target 15_07_pcl_io
cd vision_examples/bin
./15_07_pcl_io                     # rewrites data/pcl_data/random_points.pcd, identical
./15_07_pcl_io my_cloud.pcd        # writes the five points somewhere else
./15_07_pcl_io -r other_cloud.pcd  # only reads, any PCD with x, y, z
```

No windows open. With `-r` nothing is written, so it is safe to use on a cloud of yours.

### What to look at

```
Saved 5 points to ../../data/pcl_data/random_points.pcd

Loaded 5 points from ../../data/pcl_data/random_points.pcd
  Width:    5
  Height:   1
  Is dense: yes

=== Range-based for loop ===
  (383.529, 815.66, 973.531)
  (187.837, 749.562, 798.404)
  (613.026, 611.175, 159.763)
  (456.533, 159.738, 102.374)
  (59.4776, 470.271, 886.964)

=== Iterator-based loop ===
...
=== Index-based access ===
  [0] (383.529, 815.66, 973.531)
...
```

The file it writes:

```
# .PCD v0.7 - Point Cloud Data file format
VERSION 0.7
FIELDS x y z
SIZE 4 4 4
TYPE F F F
COUNT 1 1 1
WIDTH 5
HEIGHT 1
VIEWPOINT 0 0 0 1 0 0 0
POINTS 5
DATA ascii
383.52908 815.66003 973.53143
187.83722 749.56177 798.40356
613.02631 611.17456 159.76309
456.53275 159.73839 102.37432
59.477619 470.27087 886.96436
```

And with `-r` and a file that does not exist:

```
[pcl::PCDReader::read] Could not find file 'nofile.pcd'.
Couldn't read file nofile.pcd
```

- **The header describes the cloud.** `FIELDS` says what each point carries, `SIZE` and `TYPE` how many bytes each field takes and of what type (F, floating point), `WIDTH` and `HEIGHT` whether the cloud is organized (not here: a single row), and `DATA` whether the data is `ascii`, `binary` or `binary_compressed`.
- **The file keeps more digits than the console**: `std::cout` prints six significant digits, and the PCD, eight.
- **Running it does not change the file of the repository.** The generator has a fixed seed, so the file comes out byte-identical on any machine: `cmp` against the original finds no difference.
- **The cloud reads as dense although it was created with `is_dense = false`.** The PCD has no field for that: the reader works it out from the data, and here there is no `NaN`.
- **If reading fails, the program stops.** Going on with an empty cloud causes failures much later, hard to trace.

### How it works

Writing and reading take one call each:

```cpp
int pcl::io::savePCDFileASCII(const std::string & file_name,
                              const pcl::PointCloud<PointT> & cloud);
int pcl::io::loadPCDFile(const std::string & file_name,
                         pcl::PointCloud<PointT> & cloud);
```

- `file_name`: the path of the file. When writing, if the folder does not exist, PCL throws a `pcl::IOException`, which the example does not catch.
- `cloud`: the cloud, of any point type. When writing, the fields of `PointT` decide what goes into `FIELDS`. When reading, the type must be compatible with the ones of the file: reading a colored cloud into a `pcl::PointCloud<pcl::PointXYZ>` works and silently drops the color, and the other way round leaves the color black, with a warning.
- `loadPCDFile` returns a negative number if the file does not exist or is malformed, and it must be checked.

The ASCII variant is readable and good for debugging, but it takes more than twice the space and much longer to load. `pcl::io::savePCDFileBinary` saves the same in binary, and `pcl::io::savePCDFileBinaryCompressed`, compressed: that is what working data should use.

The cloud is set up before filling it: `width` = 5 and `height` = 1 declare it unorganized, and `points.resize` allocates the points. The values come from a `std::mt19937` seeded with 42 instead of `rand()`: the generator is specified by the standard, so every machine produces the same five points. The one that is read is handled through `pcl::PointCloud<pcl::PointXYZ>::Ptr`, a shared pointer (`std::shared_ptr` in recent PCL versions), which is what almost every function of the library takes.

### Things to try

1. Generate 100 000 points and save them with the three variants. How much space does each file take, and how long does it take to read?
2. Change the type to `pcl::PointXYZRGB` and give the points a color. Which new fields show up in `FIELDS`, and how is the color stored?
3. Read `milk_carton.pcd`, which has color, with `-r ../../data/pcl_data/milk_carton.pcd`. Does PCL warn that it has dropped anything?
4. Copy `random_points.pcd`, change `POINTS 5` into `POINTS 6` and read it with `-r`. What does `loadPCDFile` return?

<a id="15_08"></a>
## 15_08 · Simple cloud viewer

Code: [`15_08_pcl_simple_visualizer`](../../15_3d_and_point_clouds/15_08_pcl_simple_visualizer/main.cpp)

Loads a PCD, prints its statistics (number of points, whether it is organized, bounding box, dimensions, bounding-box center and centroid) and shows it with `pcl::visualization::CloudViewer`, which displays a cloud in three lines of code and is the quick way to check that a file holds what it should.

### Build and run

```bash
cmake --build vision_examples/build --target 15_08_pcl_simple_visualizer
cd vision_examples/bin
./15_08_pcl_simple_visualizer                                  # data/pcl_data/head.pcd
./15_08_pcl_simple_visualizer ../../data/pcl_data/milk_carton.pcd     # any PCD
```

The *PCL Simple Cloud Viewer* window opens, with a black background and axes of length 1. Besides the mouse, `r` resets the camera, `j` saves a screenshot, `+` and `-` change the point size, and `q` or closing the window ends it. `g` toggles a scale grid.

### What to look at

```
=== Point Cloud Statistics ===
Total points: 100000
Is organized: No

Bounding Box:
  Min: (-0.088, -0.134, -0.063)
  Max: (0.090, 0.127, 0.148)

Dimensions:
  Width (X):  0.178
  Depth (Y):  0.260
  Height (Z): 0.212

Bounding-box center: (0.001, -0.004, 0.043)
Centroid (mean of all points): (-0.000, -0.023, 0.049)
```

- **The bounding-box center is not the centroid.** The first depends only on the extreme points, and the second is the mean of all of them. They differ mostly in Y, because the points are not spread evenly on both sides.
- **The cloud is not organized**: 100 000 points in a single row, so no width or height is printed.
- **The axes are 1 long and the head about 0.2**: when the window opens, the cloud looks small next to them. Zoom in with the wheel.

### How it works

The statistics come from two functions:

```cpp
void pcl::getMinMax3D(const pcl::PointCloud<PointT> & cloud, PointT & min_pt, PointT & max_pt);

unsigned int pcl::compute3DCentroid(const pcl::PointCloud<PointT> & cloud,
                                    Eigen::Vector4f & centroid);
```

- `getMinMax3D` returns the corners of the axis-aligned box that encloses the cloud.
- `compute3DCentroid` returns the mean of the points in a four-component vector, the last one set to 1, and the number of valid points it used.

The viewer is created with a title, `showCloud` hands it the cloud and `runOnVisualizationThreadOnce` registers a function that runs once on the viewer thread, here to set the background and the axes. The viewer runs on its own thread, so the program only waits for the window to close (`wasStopped`). `vtkObject::GlobalWarningDisplayOff()` silences the VTK warnings.

### Things to try

1. Change `addCoordinateSystem(1.0)` into `0.1`. What do you see when the window opens?
2. Open `tabletop_scene.pcd`. Is it organized? What width and height does it have?
3. Compare the bounding-box center and the centroid of `milk_carton.pcd`. In which axis do they differ most?
4. Press `j` in the viewer. Where is the screenshot saved, and under what name?

<a id="15_09"></a>
## 15_09 · Advanced cloud viewer

Code: [`15_09_pcl_advanced_visualizer`](../../15_3d_and_point_clouds/15_09_pcl_advanced_visualizer/main.cpp)

Generates a synthetic cloud, an ellipse extruded along Z with a color gradient from red to green to blue, and goes through `PCLVisualizer`, the working tool of PCL, in seven modes: plain cloud, per-point color, single color, normals as arrows, geometric primitives, two side-by-side views and mouse and keyboard events.

### Build and run

```bash
cmake --build vision_examples/build --target 15_09_pcl_advanced_visualizer
cd vision_examples/bin
./15_09_pcl_advanced_visualizer -s     # plain cloud
./15_09_pcl_advanced_visualizer -r     # color of each point
./15_09_pcl_advanced_visualizer -c     # single color, green
./15_09_pcl_advanced_visualizer -n     # normals as arrows
./15_09_pcl_advanced_visualizer -a     # line, sphere, plane and cone
./15_09_pcl_advanced_visualizer -v     # two views, two normal radii
./15_09_pcl_advanced_visualizer -i     # click to place labels
```

Without an option it prints the help and exits. A *3D Viewer* window opens (*Interactive Viewer* in `-i` mode), closed with `q`. In `-i` mode, every left click places a *clicked here* label where it was pressed, and `r` removes them all (and, as in any PCL viewer, resets the camera).

### What to look at

With `-v`:

```
Mode: Dual Viewports
    Side-by-side comparison with different normal radii

Generating synthetic point cloud...
    Creating 3D elliptic cylinder
    Applying color gradient (R-G-B)
  Point cloud generated successfully!

=== Point Cloud Information ===
  Total points (XYZRGB): 2920
  Total points (XYZ):    2920
  Cloud width:           2920
  Cloud height:          1
  Is organized:          No

  Bounding Box:
    Min: (-0.500, -1.000, -1.000)
    Max: (0.500, 1.000, 0.950)
===============================

Computing surface normals...
    Computing normals with radius 0.05...
    Computing normals with radius 0.10...
  Normal computation complete!
```

- **The shape is an elliptic cylinder**: rings with semi-axes 0.5 and 1 stacked from Z = −1 upwards.
- **The maximum Z is 0.95, not 1**: the loop adds 0.05 in `float`, and through rounding the last step overshoots 1 and is left out.
- **The two views compare two normal radii, 0.05 and 0.10.** The `-n` mode uses those of radius 0.10.

### How it works

Everything goes through two calls of `PCLVisualizer`:

```cpp
bool PCLVisualizer::addPointCloud(const typename pcl::PointCloud<PointT>::ConstPtr & cloud,
                                  const std::string & id = "cloud", int viewport = 0);

bool PCLVisualizer::setPointCloudRenderingProperties(int property, double value,
                                                     const std::string & id = "cloud",
                                                     int viewport = 0);
```

- `id`: each cloud is identified by a string, and adding two with the same `id` fails: the function returns `false` and the second one does not appear. It is the most common mistake with the class.
- `viewport`: the index of the view returned by `createViewPort()`. The `-v` mode creates two, each with its half of the window, its background and its text.
- `property`: constants such as `PCL_VISUALIZER_POINT_SIZE` or `PCL_VISUALIZER_OPACITY`. Raising the point size is essential for a downsampled cloud to be visible.
- A color handler can be passed between `cloud` and `id`: `PointCloudColorHandlerRGBField` uses the color of each point (`-r`), and `PointCloudColorHandlerCustom`, a fixed one (`-c`).

The normals are computed with `pcl::NormalEstimation`, a `pcl::search::KdTree` to find the neighbors and `setRadiusSearch`, and drawn with `addPointCloudNormals(cloud, normals, 10, 0.05, "normals")`: one arrow of 0.05 every ten points. The primitives are added with `addLine`, `addSphere`, `addPlane` and `addCone`, the last two with their coefficients in a `pcl::ModelCoefficients`. The events are registered with `registerKeyboardCallback` and `registerMouseCallback`, which take a function and a pointer to whatever it needs (here, the viewer itself).

### Things to try

1. In `-v` mode, change the second radius to 0.5. What happens to the normals at the narrow ends of the ellipse?
2. Add the same cloud twice with the same `id`. What does `addPointCloud` return and what do you see?
3. Change the level of `addPointCloudNormals` from 10 to 1. Can you still make out the shape?
4. In `-a` mode, change the seven coefficients of the cone one by one. What does each one control?

<a id="15_10"></a>
## 15_10 · ICP with PCL

Code: [`15_10_pcl_icp`](../../15_3d_and_point_clouds/15_10_pcl_icp/main.cpp)

Generates a cloud of five points, applies a known transformation to it (a 5° rotation about Z and a translation of (0.7, 0.3, 0)) and checks whether the PCL ICP recovers it. Since the answer is known, it compares the estimated matrix with the true one and decomposes the rotation into Euler angles.

### Build and run

```bash
cmake --build vision_examples/build --target 15_10_pcl_icp
cd vision_examples/bin
./15_10_pcl_icp
```

It takes no arguments. Two *ICP Visualization* windows open one after the other: the first with the source in blue and the target in green, and the second, after ICP, also with the aligned cloud in red, with large semi-transparent points. Each one is closed with `q`.

### What to look at

```
=== Generating Source Point Cloud ===
Source cloud has 5 points:
  Point 0: (-0.93306,-0.340072,0.381271)
  Point 1: (-0.155027,-0.58747,-0.499743)
...
=== Configuring ICP Algorithm ===
ICP Parameters:
  Max iterations: 50
  Transformation epsilon: 1.000000e-08
  Euclidean fitness epsilon: 0.000001
  Max correspondence distance: 1000.000000

=== ICP Results ===
  ICP has CONVERGED successfully!
  Fitness Score: 0.000000
...
Euler Angles (degrees):
  Roll:  0.000002°
  Pitch: -0.000005°
  Yaw:   4.999986°
...
Transformation Error (estimated - expected, ~0 if converged):
     -0.000000   -0.000000    0.000000    0.000000
     -0.000000   -0.000000   -0.000000   -0.000000
      0.000000    0.000000   -0.000000    0.000000
      0.000000    0.000000    0.000000    0.000000
```

- **ICP recovers the transformation**: 4.999986° of yaw, a translation of (0.7, 0.3, 0) and an error that does not reach the sixth decimal.
- **The points fall inside the cube from −1 to 1.** The PCL tutorial the example comes from writes `1024 * rand()`, which overflows an int and gave that range by accident: the example generates it explicitly.

### How it works

```cpp
pcl::IterativeClosestPoint<PointSource, PointTarget> icp;
icp.setInputSource(source_cloud);        // the cloud that moves
icp.setInputTarget(target_cloud);        // the reference one
icp.setMaximumIterations(int n);
icp.setTransformationEpsilon(double e);
icp.setEuclideanFitnessEpsilon(double e);
icp.setMaxCorrespondenceDistance(double d);
icp.align(pcl::PointCloud<PointSource> & output);
```

- `setMaxCorrespondenceDistance`: the most important parameter and the most neglected one. Pairs farther apart than d do not enter the computation. Too large, the outliers drag the solution. Too small, it cannot converge from a poor initialization, because the right correspondences are discarded along with the wrong ones. The usual strategy is to start large and shrink it. Here it is 1000, because with five points there are no outliers.
- `setTransformationEpsilon`: stop when the transformation of one iteration changes less than this value (10⁻⁸).
- `setEuclideanFitnessEpsilon`: stop when the relative change of the mean error between two iterations falls below this value (10⁻⁶).
- `setMaximumIterations`: cap on the iterations (50).
- `align()`: leaves the aligned cloud in `output` and takes an initial transformation as an optional second argument, which is where ICP is given the rough estimate it needs.
- `hasConverged()` and `getFitnessScore()`: both must be checked. Having converged does not mean being right, and the fitness, the mean squared distance between correspondences, is what lets you suspect it.
- `pcl::IterativeClosestPointWithNormals` implements the point-to-plane metric. It needs a point type with normals and usually converges in fewer iterations.

`getFinalTransformation()` returns the T such that T · source = target. Since the target was built as `known_transform` · source, the estimate must be `known_transform`, not its inverse. The Euler angles are taken from the rotation matrix in Z-Y-X order (yaw, pitch and roll).

### Things to try

1. Raise the rotation in steps of 5°. From which angle does ICP stop recovering the transformation? And if you first align the centroids of both clouds?
2. Scale the points to [0, 1024). Does ICP recover the same 5° rotation? Which ICP parameter has to change, and why?
3. Lower `setMaxCorrespondenceDistance` to 0.1. Does it converge? What fitness does it give?
4. Generate 500 points and add 50 outliers to the target only. What happens to the error of the transformation?

<a id="15_11"></a>
## 15_11 · Model fitting with RANSAC

Code: [`15_11_pcl_ransac_model_fitting`](../../15_3d_and_point_clouds/15_11_pcl_ransac_model_fitting/main.cpp)

Generates a synthetic cloud of 500 points, a plane z = −(x + y) where half of the points are outliers or a sphere of radius 1 where one in five is, and recovers the model with RANSAC. It prints the coefficients it finds next to the true ones, and the window shows all the points or only the inliers.

### Build and run

```bash
cmake --build vision_examples/build --target 15_11_pcl_ransac_model_fitting
cd vision_examples/bin
./15_11_pcl_ransac_model_fitting        # the points of the plane
./15_11_pcl_ransac_model_fitting -f     # the inliers of the plane
./15_11_pcl_ransac_model_fitting -s     # the points of the sphere
./15_11_pcl_ransac_model_fitting -sf    # the inliers of the sphere
```

A *3D Viewer* window opens, closed with `q`.

### What to look at

With `-f`:

```
Generated 500 points: 250 on the plane and 250 outliers
  True:   normal (0.577, 0.577, 0.577), d = 0.000
  RANSAC: normal (0.577, 0.577, 0.577), d = 0.000
Points within 0.01 of it: 259, 250 of the 250 of the plane and 9 outliers
```

With `-sf`:

```
Generated 500 points: 400 on the sphere and 100 outliers
  True:   center (0.000, 0.000, 0.000), radius 1.000
  RANSAC: center (0.000, 0.000, 0.000), radius 1.000
Points within 0.01 of it: 404, 400 of the 400 of the sphere and 4 outliers
```

Without options nothing is fitted, and neither with `-s`:

```
Generated 500 points: 250 on the plane and 250 outliers
Nothing is fitted: use -f to fit the plane with RANSAC
```

- **Without `-f`, the plane is surrounded by a cloud of outliers**, and with `-f` only the points within 0.01 of it are left. The same happens with the sphere between `-s` and `-sf`.
- **The coordinates go from −1 to 1**, and on the sphere x and y are taken inside the unit disc, so that the sphere of radius 1 has a z for every point.
- **RANSAC recovers the exact model and all of its points**, even though half of the cloud of the plane are outliers.
- **It also accepts a few outliers: 9 on the plane and 4 on the sphere.** They fell by chance within 0.01 of the model, and RANSAC cannot tell them apart: it only looks at the distance.

### How it works

```cpp
pcl::SampleConsensusModelPlane<PointT>::Ptr model(
    new pcl::SampleConsensusModelPlane<PointT>(cloud));
pcl::RandomSampleConsensus<PointT> ransac(model);
ransac.setDistanceThreshold(double t);
ransac.computeModel();
ransac.getInliers(std::vector<int> & inliers);
ransac.getModelCoefficients(Eigen::VectorXf & coefficients);
```

- `setDistanceThreshold`: the tolerance within which a point belongs to the model (0.01 here). It is the critical parameter, and on real data it is set from the sensor noise, not by eye: with an RGB-D camera at two meters, 2 % of 2 m is about 4 cm, and asking for less guarantees the real plane is not found.
- Changing the model means changing the class: `SampleConsensusModelSphere` for spheres, `...Cylinder` for cylinders, `...Line` for lines. Each one needs a different minimum number of points per hypothesis: three for a plane and four for a sphere.
- `getInliers` returns the indices of the points within the tolerance, and `pcl::copyPointCloud(*cloud, inliers, *final)` copies them into another cloud.
- `getModelCoefficients` returns the model: (a, b, c, d) for the plane ax + by + cz + d = 0, with a normal (a, b, c) of length 1, and the center and the radius for the sphere. The sign of the normal is arbitrary, because (a, b, c, d) and its opposite are the same plane. The example flips it if needed so that it points like the true one, (0.577, 0.577, 0.577), which is that of x + y + z = 0.
- Inside a pipeline, `pcl::SACSegmentation` is preferred: it wraps the same with the `setInputCloud()` / `segment()` interface of the rest of the library and also returns the coefficients (a, b, c, d) of the plane ([15_13](#15_13)).

### Things to try

1. Raise the threshold (`DISTANCE_THRESHOLD`) to 0.1 and lower it to 0.001. How many outliers does it accept in each case? Are the coefficients still exact?
2. Add to the points of the plane a noise of a few hundredths in z, like that of a sensor. How many does RANSAC recover with the threshold of 0.01? What threshold would you set?
3. Raise the share of outliers of the plane to 80 % and to 95 %. Up to where does RANSAC find the plane?
4. Fit a sphere to the points of the plane: in `main.cpp`, leave only `-s` in the condition of `sphere`, and run it with `-sf`. What does RANSAC find?

<a id="15_12"></a>
## 15_12 · Incremental registration of several clouds

Code: [`15_12_pcl_registration`](../../15_3d_and_point_clouds/15_12_pcl_registration/main.cpp)

Chains the registration of a sequence of RGB-D captures to bring them all into the frame of the first: each cloud is aligned with the previous one by a non-linear ICP and the transformation is accumulated. Along the way it applies almost everything the chapter presents: downsampling with `VoxelGrid`, normals and curvature, and a four-dimensional point representation, (x, y, z, curvature), so that the matching takes the local shape into account and not only the position.

### Build and run

```bash
cmake --build vision_examples/build --target 15_12_pcl_registration
cd vision_examples/bin
./15_12_pcl_registration                            # data/pcl_data/room_scan_*.pcd
./15_12_pcl_registration a.pcd b.pcd c.pcd          # any sequence, in order
```

A window split in two opens: on the left, the source (red) and target (green) of each pair as they come, and on the right, the alignment iteration by iteration, colored by curvature. **Press Enter in the window** to start each pair and again to move on to the next one. Closing the window or pressing `q` ends the program at any time. Each aligned pair is saved in the current folder as `result_00N.pcd` (files git ignores).

### What to look at

```
No files specified, using default pattern: /pcl_data/room_scan_*


=== Loading PCD Files ===
  Loading: ../../data/pcl_data/room_scan_1.pcd...  (249647 points)
  ...
Total files loaded: 5

Processing Pair 1 of 4
  Source: ../../data/pcl_data/room_scan_1.pcd (249647 points)
  Target: ../../data/pcl_data/room_scan_2.pcd (249931 points)
  - Downsampling clouds (leaf size: 0.05)... Done
    Source: 249647 - 5756 points
    Target: 249931 - 5649 points
  - Computing surface normals and curvature (K=30)... Done
  - Configuring ICP-NL algorithm...
    Transformation Epsilon: 1e-6
    Max Correspondence Distance: 0.1
  - Applying final transformation... Done

   Saved: result_001.pcd (499578 points)
...
   Saved: result_004.pcd (489550 points)

Registration Complete!
Total pairs processed: 4
```

- **The 5 cm voxel leaves about 5700 of the 250 000 points of each capture.** ICP works on those reduced versions, but the transformation is applied to the full clouds.
- **Each `result_00N.pcd` holds one pair, not the whole model**: between 489 000 and 500 000 points, the sum of the two captures, already in the frame of the first one. The model is the union of the four files.
- **The program prints no alignment error.** The quality is judged on the right view, and without loop closure the error of each pair is carried into all the following ones.

### How it works

Each pair goes through four steps:

1. `pcl::VoxelGrid` with 0.05 leaves reduces both clouds.
2. `pcl::NormalEstimation` with the 30 nearest neighbors computes the normal and the curvature of every point, into `pcl::PointNormal` clouds.
3. `MyPointRepresentation` derives from `pcl::PointRepresentation` and gives ICP four coordinates per point, (x, y, z, curvature), through `setPointRepresentation`.
4. `pcl::IterativeClosestPointNonLinear` aligns, with a transformation epsilon of 10⁻⁶ and a maximum correspondence distance of 0.1.

`IterativeClosestPointNonLinear` solves each step with Levenberg-Marquardt instead of with the closed-form Kabsch solution. It is slower per iteration and more stable when the correspondences are noisy. The example runs it in 30 rounds of two iterations (`setMaximumIterations(2)`), draws the state after each round and, when the transformation stops changing between two rounds, shrinks the maximum correspondence distance by 0.001: start tolerant and tighten. The transformations of the rounds accumulate in `Ti`.

ICP aligns cloud i − 1 with cloud i, so bringing cloud i into the frame of i − 1 takes the inverse, `Ti.inverse()`. The global transformation accumulates with `GlobalTransform *= pairTransform`, and every result is taken to the frame of the first cloud before it is saved. That is also the structural problem of incremental registration: the error of every pair enters `GlobalTransform`, and the drift grows without bound along the sequence. Closing the loop is what separates odometry from SLAM.

### Things to try

1. Remove the curvature from the representation (`nr_dimensions_ = 3`). Does it show in the alignment of any pair?
2. Replace `IterativeClosestPointNonLinear` by `IterativeClosestPoint`. Do the time or the result change?
3. Raise the voxel side to 0.1. How many points are left, and is the alignment still right?
4. Pass the captures in reverse order. In the frame of which one does the model end up?

<a id="15_13"></a>
## 15_13 · Plane segmentation and clustering

Code: [`15_13_pcl_plane_clustering`](../../15_3d_and_point_clouds/15_13_pcl_plane_clustering/main.cpp)

The 3D perception pipeline of the book, on a real RGB-D capture of a table with objects on it: it removes the points without a measurement, downsamples, extracts the dominant plane with RANSAC, separates it and clusters what is left into objects, printing the numbers of every step. The book figure shows the same steps on a staged scene, and here the numbers come from a real sensor, with its noise and its holes.

### Build and run

```bash
cmake --build vision_examples/build --target 15_13_pcl_plane_clustering
cd vision_examples/bin
./15_13_pcl_plane_clustering                  # tabletop_scene.pcd
./15_13_pcl_plane_clustering my_scene.pcd     # any capture
```

The *3D perception pipeline* window opens, with a white background, the plane in light gray and each object in its own color. It is closed with `q`.

### What to look at

```
=== 3D perception pipeline ===
Loaded 307200 points, 241407 with a valid measurement
Voxel grid of 1 cm: 241407 -> 25248 points (10.4587 %)
Dominant plane: 22233 points (88.0585 % of the cloud)
  normal (-0.00531208, -0.820198, -0.572055)
Remaining after removing the plane: 3015 points
Clustering at 3 cm: 6 objects above 150 points
  object 1: 738 points
  object 2: 698 points
  object 3: 536 points
  object 4: 359 points
  object 5: 189 points
  object 6: 162 points
```

- **The table takes 88 % of the cloud.** That is why this step comes before the clustering: while it is there, all the objects stay joined through it.
- **The normal points mostly towards −Y**, which in the camera frame (Y pointing down) is up: it is the table, seen at an angle, and not a wall.
- **The smallest object has 162 points, close to the minimum of 150.** That threshold is what separates the objects from the specks of noise.
- **The output is the same on every run**: the RANSAC of PCL always starts from the same seed.

### How it works

```cpp
pcl::VoxelGrid<PointT> voxel;
voxel.setInputCloud(cloud);
voxel.setLeafSize(float lx, float ly, float lz);
voxel.filter(pcl::PointCloud<PointT> & output);

pcl::SACSegmentation<PointT> seg;
seg.setModelType(pcl::SACMODEL_PLANE);
seg.setMethodType(pcl::SAC_RANSAC);
seg.setDistanceThreshold(double t);
seg.segment(pcl::PointIndices & inliers, pcl::ModelCoefficients & coefficients);

pcl::EuclideanClusterExtraction<PointT> ec;
ec.setClusterTolerance(double t);
ec.setMinClusterSize(int n);
ec.setMaxClusterSize(int n);
ec.extract(std::vector<pcl::PointIndices> & clusters);
```

- **First of all**, `pcl::removeNaNFromPointCloud` removes the pixels without a measurement: a `NaN` poisons every centroid and every distance it takes part in.
- `setLeafSize`: the side of the voxel, in meters (0.01). The three values are usually equal. Besides reducing the points, it evens out the density between near and far.
- `setDistanceThreshold`: the tolerance of the plane (0.015). The example also asks for 500 hypotheses (`setMaxIterations`) and a final refit on the inliers (`setOptimizeCoefficients`).
- `coefficients`: the four numbers (a, b, c, d) of the plane ax + by + cz + d = 0. The vector (a, b, c) is the normal, and checking where it points is how you tell the floor from a wall.
- `pcl::ExtractIndices` separates the two parts: with `setNegative(false)` it keeps the plane and with `setNegative(true)`, everything else, which is what feeds the clustering.
- `setClusterTolerance`: the maximum distance between neighboring points of the same cluster (0.03). It decides whether two objects that touch come out as one or as two.
- `setMinClusterSize` and `setMaxClusterSize`: discard the tiny clusters, which in a real capture are almost always noise, and the huge ones (150 and 100 000).
- `setSearchMethod`: clustering, like ICP, needs a `pcl::search::KdTree`, or the neighbor search is quadratic.

### Things to try

1. Change `CLUSTER_TOLERANCE` to 0.01 and to 0.1. From which value do two objects merge, and below which does one split? How are those limits related to the voxel side?
2. Lower `MIN_CLUSTER` to 50 and to 100. How many objects come out now?
3. Change `LEAF_SIZE` to 0.005 and to 0.02. What happens to the percentage of the plane and to the objects?
4. Call `seg.segment` again on what is left after removing the table. Which second plane does it find?

<a id="15_14"></a>
## 15_14 · Object recognition by correspondences

Code: [`15_14_pcl_correspondence`](../../15_3d_and_point_clouds/15_14_pcl_correspondence/main.cpp)

Finds a known object (a milk carton, `milk_carton.pcd`) inside a scene (`tabletop_scene.pcd`), with its full six-degree-of-freedom pose. It is the three-dimensional analogue of the matching of chapter 13: keypoints by uniform sampling, a SHOT descriptor for each one, nearest-neighbor matching in descriptor space and grouping of the geometrically consistent correspondences.

### Build and run

```bash
cmake --build vision_examples/build --target 15_14_pcl_correspondence
cd vision_examples/bin
./15_14_pcl_correspondence                         # milk_carton.pcd in the scene, with Hough3D
./15_14_pcl_correspondence --algorithm GC          # geometric consistency
./15_14_pcl_correspondence model.pcd scene.pcd -k -c --descr_rad 0.03
```

`-k` and `-c` start with the keypoints and the correspondences on show, and `-r` scales every radius by the resolution of the model. `--model_ss`, `--scene_ss`, `--rf_rad`, `--descr_rad`, `--cg_size` and `--cg_thresh` change the parameters (the value goes after a space). A window opens with the scene and every instance found in red. `k` shows or hides the keypoints (blue) and `c`, the correspondences (green lines to a copy of the model moved to one side). `q` ends it.

### What to look at

```
  Model: ../../data/pcl_data/milk_carton.pcd (12575 points)
  Scene: ../../data/pcl_data/tabletop_scene.pcd (307200 points)
...
Extracting keypoints via uniform sampling...
  Model keypoints: 686 / 12575
  Scene keypoints: 3747 / 307200

Computing SHOT352 descriptors... Done

Finding correspondences with KdTree... 1798 found

Performing correspondence grouping...
  Algorithm: Hough3D
...
=== Recognition Results ===
Model instances found: 1

Instance 1:
  Correspondences: 17

      |  0.969 -0.112  0.219 |
  R = |  0.108  0.994  0.031 |
      | -0.221 -0.006  0.975 |

  t = < -0.157, 0.218, -0.042 >
```

With `--algorithm GC`:

```
Model instances found: 2

Instance 1:
  Correspondences: 31
...
  t = < -0.146, 0.214, -0.042 >

Instance 2:
  Correspondences: 5

      |  0.134 -0.829 -0.543 |
  R = | -0.699  0.310 -0.645 |
      |  0.703  0.465 -0.538 |

  t = < -0.306, -0.412, -1.069 >
```

- **Of 1798 correspondences, only 17 survive the grouping.** Almost all of them are wrong, and the grouping is the filter: it keeps only those that agree on one pose.
- **Both algorithms agree on the first instance**, with almost the same pose (t = (−0.157, 0.218, −0.042) against (−0.146, 0.214, −0.042)).
- **GC finds a second instance with only five correspondences** and a pose unrelated to the first one. Every consistent group gives an independent hypothesis, which is how several instances are detected, but weak hypotheses get through as well.

### How it works

The steps and their parameters:

- **Normals**: `pcl::NormalEstimationOMP` with the 10 nearest neighbors, in parallel.
- **Keypoints**: `pcl::UniformSampling` with radius `model_ss` (0.01) on the model and `scene_ss` (0.03) on the scene, coarser because the scene is much larger.
- **Descriptors**: `pcl::SHOTEstimationOMP`, a histogram of orientations of 352 values computed in a local reference frame, with radius `descr_rad` (0.02). It must cover enough geometry to be distinctive and not so much that it takes in the background. It is the parameter that affects the result most.
- **Matching**: a `pcl::KdTreeFLANN` on the model descriptors finds, for every scene descriptor, the nearest one, accepted if the squared distance is below 0.25.
- **Grouping**: `pcl::Hough3DGrouping` votes in a three-dimensional accumulator of cells of side `cg_size` (0.01), like the Hough transform, and needs a reference frame per keypoint, computed by `pcl::BOARDLocalReferenceFrameEstimation` with radius `rf_rad` (0.015). `pcl::GeometricConsistencyGrouping` accepts groups of correspondences whose mutual distances agree. `cg_thresh` (5) is the minimum number of votes in Hough3D; in GC a group must exceed it, but the final refinement can leave fewer.

`recognize()` returns a 4 × 4 transformation and the correspondences of every instance.

### Things to try

1. Raise `--cg_thresh` to 8 with `--algorithm GC`. Does the second instance still show up?
2. Change `--descr_rad` to 0.01 and to 0.04. How many correspondences are left, and is the carton still found?
3. Run with `-r`. What resolution does the model have and which radii result?
4. Lower the matching threshold from 0.25 to 0.1. What happens to the number of correspondences and of instances?

---

[Guide index](README.md) · [Versión en español](../es/15_3d_and_point_clouds.md)
