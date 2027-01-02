# Chapter 16 · Optical flow and tracking

[Versión en español](../es/16_optical_flow_and_tracking.md) · [Guide index](README.md)

Guide to the examples of chapter 16 of the book. Each section covers one example of the [`16_optical_flow_and_tracking`](../../16_optical_flow_and_tracking/) folder: what it does, how to run it, what output to expect, how it works and what to try next. The commands are written from the root of the repository, with the examples already configured as the [installation guide](installation.md) explains.

The first four process by default the town-square video the figures of the chapter are made with (`town_square.mp4`, people walking seen from above, 1920 × 1080 at 25 fps) and accept another one as an argument. [16_06](#16_06) uses a different video, and [16_05](#16_05) and [16_07](#16_07) read none: the first follows the mouse and the second simulates its own data. The second program of [16_03](#16_03), `horn_schunck.cpp`, does not read any either: it draws its scene. Since the video does not fit on a normal screen, the windows show a copy reduced to 800 pixels on its longer side, but the computation runs at the resolution the frame is read at, except in [16_03](#16_03), which halves it by default.

| Example | What it does | Book section |
|---------|--------------|--------------|
| [16_01](#16_01) | Accumulates frame differences with growing weights and shows them as a heat map | *Difference method* |
| [16_02](#16_02) | Tracks Shi-Tomasi corners with pyramidal Lucas-Kanade and draws their trails | *Lucas-Kanade* |
| [16_03](#16_03) | Computes Farnebäck's dense flow and paints it in color, and programs the one of Horn and Schunck on a scene whose motion is known | *Farnebäck and OpenCV's dense flow* and *Horn-Schunck* |
| [16_04](#16_04) | Learns the background with MOG2, drops the shadows and boxes whatever moves | *Background subtraction* |
| [16_05](#16_05) | Follows the mouse, with added noise, with a constant-velocity Kalman filter | *The Kalman filter* |
| [16_06](#16_06) | Pits CamShift against CSRT on the same object, and times them | *Other tracking methods* |
| [16_07](#16_07) | Fuses wheels, gyroscope and visual odometry with an extended Kalman filter | *Wheels, gyroscope and visual odometry* |

<a id="16_01"></a>
## 16_01 · Accumulated frame difference

Code: [`16_01_frame_difference`](../../16_optical_flow_and_tracking/16_01_frame_difference/main.cpp)

Implements the accumulated differences equation of the book: it reads a block of n frames, accumulates the difference of each one from the first with a weight that grows with the time distance, and normalizes the result to show it as a heat map. The number of frames can be changed on the fly, which is the quick way to see the trade-off between robustness to noise and length of the trail.

### Build and run

```bash
cmake --build vision_examples/build --target 16_01_frame_difference   # or: make, in the example folder
cd vision_examples/bin
./16_01_frame_difference                         # the town-square video, n = 4
./16_01_frame_difference --frames=8              # n between 2 and 20 (also -f=8)
./16_01_frame_difference my_video.mp4 -f=8       # any video
```

A single window opens, *Motion Detection*: on the left, the last frame of the block in gray, and on the right, the accumulated difference. The keys are `+` and `-` (also `=` and `_`) to change n between 2 and 20, `c` to toggle between the color map and gray, the space bar to pause, and `q` or `ESC` to quit. Each key writes its new value to the console. The video starts again when it ends.

### What to look at

```
=== Motion Detection (Frame Differences) ===
Video: ../../data/town_square.mp4
Accumulating 4 frames
```

A value of `--frames` out of range is clamped without warning: with `-f=30` the last line reads `Accumulating 20 frames`.

- **The trail is not uniform.** The place a person took in the first frame of the block shows up in every difference as soon as they move away, so it accumulates the sum of all the weights. Each later position shows up only in the difference of its own frame, with the weight of that frame: the most recent ones weigh more and the intermediate ones fade towards the past.
- **Each result uses up n new frames.** The blocks do not overlap: with n = 4 the video moves four frames forward for each image shown, so raising n speeds up the playback and lengthens the trails. The `FPS` label counts results, not video frames.
- **The normalization is relative to each block.** `cv::NORM_MINMAX` stretches each result between 0 and 255, so the maximum is always red however small the motion. If nothing moved, what would be stretched up to red is the sensor noise.
- **The example does not threshold.** It stops at the accumulated map. Thresholding it and cleaning the mask with a morphological opening (chapter 11) is the next step of any motion detector, and the first exercise below.

### How it works

Each frame is converted to gray with `cv::cvtColor` as soon as it is read, and a single function computes the difference:

```cpp
void cv::absdiff(cv::InputArray src1, cv::InputArray src2,
                 cv::OutputArray dst);
```

- `src1` and `src2`: the two images to compare, of the same size and type. It pays to convert them to gray first: in color, the difference is computed channel by channel and the chromatic noise of the sensor goes into the result.
- `dst`: the absolute value of the subtraction, of the same type as the input. The difference of two 8-bit images fits in 8 bits, but the weighted sum of several does not, and that is why the example converts each difference to `CV_32F` before accumulating it.

The accumulation is the equation of the book, with indices from 0: the weight k / (n − 1) of frame k is the (k − 1) / (n − 1) of the equation, which counts from 1.

```cpp
cv::Mat diff_acc = cv::Mat::zeros(frames[0].size(), CV_32F);
for (int k = 1; k < num_frames; ++k) {
  cv::absdiff(frames[0], frames[k], diff);
  diff.convertTo(diff, CV_32F);
  diff_acc += (static_cast<float>(k) / (num_frames - 1)) * diff;
}
```

To show it, `cv::normalize` takes the result to [0, 255], it is converted to `CV_8U` and colored:

```cpp
void cv::applyColorMap(cv::InputArray src, cv::OutputArray dst, int colormap);
```

- `src`: the 8-bit, single-channel image.
- `colormap`: the palette. The example uses `cv::COLORMAP_JET`, from blue (low) to red (high), which makes visible the low values that in gray blend with black.

### Things to try

1. Threshold `diff_acc` and apply an opening with a 5 × 5 element. Which threshold separates the people from the noise? Does the same one work when n changes?
2. Give every difference the same weight. Does the shape of the trail change?
3. Make the blocks overlap: keep the last n frames in a queue and produce one result per frame read. How does the playback speed change?
4. Replace `cv::NORM_MINMAX` with a fixed scale, the same for every result. What do you see now when the scene barely moves?

<a id="16_02"></a>
## 16_02 · Sparse flow with Lucas-Kanade

Code: [`16_02_sparse_flow`](../../16_optical_flow_and_tracking/16_02_sparse_flow/main.cpp)

Detects Shi-Tomasi corners in the first frame and tracks them with pyramidal Lucas-Kanade up to the end of the video, drawing the trail of each point. It is the process of the book figure on sparse flow, but without the forward-backward check and with other parameters.

### Build and run

```bash
cmake --build vision_examples/build --target 16_02_sparse_flow   # or: make, in the example folder
cd vision_examples/bin
./16_02_sparse_flow                   # the town-square video
./16_02_sparse_flow my_video.mp4      # any video
```

A single window opens, *Frame*, with a circle on each tracked point and the trail it has left since the start. `q` or `ESC` close it early. When the video ends (340 frames after the first) the program finishes and the window closes by itself.

### What to look at

The program writes nothing to the console. Repeating its calls while printing the number of live points, on the town-square video `cv::goodFeaturesToTrack` reaches its cap of 100 corners, 87 are left after 100 frames, 57 after 200 and 36 at the end.

- **The count only goes down.** The points are detected only once, in the first frame, and the lost ones are dropped with nothing to replace them. Detecting again when the count falls below a minimum is one of the exercises of the chapter.
- **The trails are never erased.** The lines are drawn on a separate image (`mask`) that is added to each frame and never cleared, so the trail of a lost point stays on screen.
- **Without the forward-backward check**, a point the method has lost without noticing keeps giving plausible positions. The book figure uses it, together with other parameters (90 points of quality 0.05, a 21 × 21 window and `maxLevel` = 3).

### How it works

The starting points come from `cv::goodFeaturesToTrack`, explained in [13_02](13_keypoints.md#13_02). Here it asks for at most 100 corners, with quality 0.3 (those above 30 % of the best one), at least 7 pixels apart and with 7 × 7 blocks. Then, in every frame:

```cpp
void cv::calcOpticalFlowPyrLK(
    cv::InputArray prevImg, cv::InputArray nextImg,
    cv::InputArray prevPts, cv::InputOutputArray nextPts,
    cv::OutputArray status, cv::OutputArray err,
    cv::Size winSize = cv::Size(21, 21), int maxLevel = 3,
    cv::TermCriteria criteria = cv::TermCriteria(
        cv::TermCriteria::COUNT + cv::TermCriteria::EPS, 30, 0.01),
    int flags = 0, double minEigThreshold = 1e-4);
```

- `prevImg` and `nextImg`: the two frames, in gray.
- `prevPts` and `nextPts`: the starting points and their estimated position. The result is **subpixel**, because the Lucas-Kanade solution is not restricted to integer values.
- `status`: 1 if the point has been found and 0 if it has been lost. Ignoring it is the most frequent mistake with this function: lost points keep a meaningless position, and carrying them along turns the trail into noise. The example keeps only those with `status` equal to 1.
- `err`: the error of each point. The example does not use it.
- `winSize`: the size of the window, the N × N of the Lucas-Kanade system. Here, 15 × 15. Large windows are more robust to noise and tolerate more motion, but they mix different objects near the edges.
- `maxLevel`: the last level of the pyramid, counting from 0. Here, 2, that is, three levels. Each extra level doubles the admissible displacement.
- `criteria`: when the iteration stops at each level. Here, after 10 iterations or when the point moves less than 0.03 pixels from one to the next.
- `minEigThreshold`: threshold on the smallest eigenvalue of the Lucas-Kanade matrix, divided by the number of pixels in the window. It is the Shi-Tomasi criterion, and it is what makes a point on a straight edge be marked as lost instead of returning the normal flow. The example leaves the default value.

At the end of each loop, the current frame becomes the previous one and the points found become the starting points.

### Things to try

1. Print `p0.size()` in every frame and call `cv::goodFeaturesToTrack` again when it falls below 60 % of the initial count (one of the exercises of the chapter). How many frames does the tracking last now?
2. Use the parameters of the book figure: quality 0.05, distance 12, a 21 × 21 window and `maxLevel` = 3. Where do the new points appear?
3. Add the forward-backward check: also track from the new frame back to the previous one and drop the points that do not come back to within one pixel of where they started. How many does it drop that `status` accepted?
4. Set `maxLevel` to 0. Which points are lost first?

<a id="16_03"></a>
## 16_03 · Dense flow: Farnebäck and Horn-Schunck

Code: [`16_03_dense_flow`](../../16_optical_flow_and_tracking/16_03_dense_flow/main.cpp) and [`horn_schunck.cpp`](../../16_optical_flow_and_tracking/16_03_dense_flow/horn_schunck.cpp)

Computes with Farnebäck's method one motion vector per pixel between every pair of consecutive frames and shows it in color with the convention of the book: the hue encodes the direction, and the brightness, the magnitude. The folder holds another program, `horn_schunck.cpp`, with the method of Horn and Schunck. OpenCV does not include it, so it is programmed with the iterative scheme of the book, and it is tried on a synthetic scene whose motion is known: a textured disk that moves over a still background.

### Build and run

```bash
cmake --build vision_examples/build --target 16_03_dense_flow 16_03_dense_flow_horn_schunck   # or: make, in the example folder
cd vision_examples/bin
./16_03_dense_flow                         # the town-square video, at half size
./16_03_dense_flow --scale=1.0             # at full resolution
./16_03_dense_flow my_video.mp4 -s=0.25    # any video, at a quarter
./16_03_dense_flow_horn_schunck            # Horn-Schunck, with the disk moving 1.5 px
./16_03_dense_flow_horn_schunck --shift=10 # with a motion too large for it
```

`16_03_dense_flow` opens a single window, *frame2*, with the flow in color. `q` or `ESC` close it early, and when the video ends the program finishes.

`16_03_dense_flow_horn_schunck` opens four, one per α (*Horn-Schunck, alpha = 0.5*, *8* and *30*) and another one with *Farneback*. In all of them the green circle is the disk and the arrows are the vectors, drawn four times longer. Any key closes them. Its options are `--shift`, the displacement of the disk in pixels, and `--iterations` (300).

### What to look at

```
Flow computed at 960x540 (--scale=0.5)
```

With `--scale=0.25` the line reads `Flow computed at 480x270 (--scale=0.25)`, and with a value outside (0, 1], such as `--scale=0`, the program refuses: `--scale must be greater than 0 and at most 1`.

- **The flow is computed on the reduced frame.** This is not the reduction for the screen, but one that changes the result: the vectors are measured in pixels of the 960 × 540 frame. The reason is cost: according to the program's own help (`--help`), Farnebäck takes 392 ms per frame at 1920 × 1080 and 132 ms at half that, against the 40 ms a 25 fps video leaves.
- **How to read the colors.** The hue gives the direction of the motion and the brightness, its speed. Black is still. The color wheel of the book figure on dense flow is the legend, and the figure is made with the same parameters as this example.
- **The brightness is relative to each pair.** The magnitude is normalized with `cv::NORM_MINMAX`, so the fastest pixel of each pair always gets full brightness, however slow it goes. The colors of two videos, or of two moments of the same one, are not comparable unless the maximum is fixed by hand.

Output of `./16_03_dense_flow_horn_schunck`:

```
Disk of radius 34 moving 1.5 px over a still background, 300 iterations

                              mean error (px)     mean flow
                              inside   outside    inside (px)
Horn-Schunck, alpha = 0.5       0.46      0.02          1.71
Horn-Schunck, alpha = 8         0.21      0.04          1.58
Horn-Schunck, alpha = 30        0.54      0.04          0.98
Farneback                       0.17      0.04          1.34
```

- **α shares the weight between the data and the smoothness.** With 0.5, each pixel listens mostly to its own gradient, and wild arrows come out where the texture is weak. With 30, smoothness rules: the field is even, but the still background holds the disk back, at 0.98 px of the 1.5. With 8 the error is the lowest of the three.
- **Outside the disk the error is small, though not zero**, and it grows with the smoothness: the motion spills over the border, because the method does not know that another object starts there.
- **Farnebäck gets here a slightly lower error than the best Horn-Schunck**, 0.17 px against 0.21, and without choosing α.
- **With `--shift=10` Horn-Schunck fails completely:**

```
                              inside   outside    inside (px)
Horn-Schunck, alpha = 0.5      11.27      0.19          5.96
Horn-Schunck, alpha = 8         9.93      0.08          2.16
Horn-Schunck, alpha = 30        9.92      0.05          0.59
Farneback                       1.44      0.25          8.60
```

The error inside the disk, about 10 px, is the one a null flow would have. The optical flow constraint is a linear approximation, valid if the displacement is smaller than the details of the texture, and this scheme has no pyramid. Farnebäck does use one: at its smallest level the 10 px are 2.5, and it is wrong by 1.44.

### How it works

```cpp
void cv::calcOpticalFlowFarneback(
    cv::InputArray prev, cv::InputArray next, cv::InputOutputArray flow,
    double pyr_scale, int levels, int winsize, int iterations,
    int poly_n, double poly_sigma, int flags);
```

- `prev` and `next`: the two frames, in gray.
- `flow`: a two-channel image (`CV_32FC2`) with the displacement (u, v) of each pixel, in pixels and in image coordinates, that is, with v positive downwards.
- `pyr_scale` and `levels`: the ratio between pyramid levels (0.5 is the classical one, each level at half size) and how many levels are used. Here, 0.5 and 3.
- `winsize`: the size of the averaging window. Here, 15. Raising it makes the field more robust and blurrier, and it is the counterpart here of the α of Horn-Schunck.
- `iterations`: iterations at each pyramid level. Here, 3.
- `poly_n` and `poly_sigma`: the size of the neighborhood the second-degree polynomial is fitted on and the width of the Gaussian that weights it. The documentation recommends 5 and 1.1, or 7 and 1.5 for a more robust but blurrier field. The example uses 5 and 1.2.
- `flags`: 0. `cv::OPTFLOW_USE_INITIAL_FLOW` starts from the contents of `flow` as an initial estimate, and `cv::OPTFLOW_FARNEBACK_GAUSSIAN` averages with a Gaussian instead of a box.

To paint it, the field is split into its two components with `cv::split` and taken to polar coordinates:

```cpp
void cv::cartToPolar(cv::InputArray x, cv::InputArray y,
                     cv::OutputArray magnitude, cv::OutputArray angle,
                     bool angleInDegrees = false);
```

- `x`, `y`: the components u and v.
- `magnitude`, `angle`: the magnitude and angle of each vector. With `angleInDegrees = true`, as here, the angle comes out in degrees, in [0, 360).

The angle goes to the hue channel, which in 8 bits lives in [0, 180), so it is divided by two. The magnitude, normalized to [0, 1], goes to the value channel, and the saturation is set to the maximum. The three channels are joined with `cv::merge`, taken to 8 bits and converted from HSV to BGR.

`hornSchunck` starts from a null flow and repeats the scheme of the book. In each iteration it computes the mean flow of the neighbors and corrects it along the gradient, just enough to bring it closer to the constraint:

```cpp
cv::filter2D(u, u_mean, -1, neighbors);
cv::filter2D(v, v_mean, -1, neighbors);
const cv::Mat common = (ix.mul(u_mean) + iy.mul(v_mean) + it) / denominator;
u = u_mean - ix.mul(common);
v = v_mean - iy.mul(common);
```

- `ix`, `iy`: the spatial derivatives, the sum of the Sobel derivatives of both frames divided by 16. The absolute values of each Sobel mask add up to 8, and there are two images.
- `it`: the temporal derivative, the difference between the two frames.
- `neighbors`: the averaging mask, with 1/6 on the four side neighbors, 1/12 on the diagonals and 0 in the center.
- `denominator`: α² + I<sub>x</sub>² + I<sub>y</sub>², which does not change from one iteration to the next. A large α makes it grow and shrinks the correction.
- `mul` multiplies element by element. The `*` operator between two `cv::Mat` is the matrix product.

The texture is Gaussian noise smoothed with σ = 2.2. The smoothing is needed: with raw noise, the gradient would change sign from one pixel to the next and the linear approximation would not hold even for a motion of one pixel.

### Things to try

1. Run it with `--scale=1.0` and measure with `cv::getTickCount` how long `cv::calcOpticalFlowFarneback` takes per frame on your machine. Does it reach the 25 fps of the video at any scale?
2. Change `winsize` to 5 and to 41. What happens to the outlines of the people?
3. Fix the maximum brightness by hand (for example, 10 pixels) instead of normalizing each pair. What do you see now in the frames with little motion?
4. Draw on top the vectors of a grid, one every 16 pixels, with `cv::arrowedLine`. Do they agree with what the colors say?
5. Try `./16_03_dense_flow_horn_schunck` with `--shift` from 1 to 5. From what displacement does it stop working? And what changes with `--iterations=30` and with `--iterations=3000`?

<a id="16_04"></a>
## 16_04 · Background subtraction with MOG2

Code: [`16_04_background_subtraction`](../../16_optical_flow_and_tracking/16_04_background_subtraction/main.cpp)

Learns the background of a fixed-camera scene with MOG2, gets the foreground mask, drops the shadows, cleans the mask with morphology and boxes the regions above a minimum area. It uses the same model as the book figure on background subtraction, and also shows the background it has learned.

### Build and run

```bash
cmake --build vision_examples/build --target 16_04_background_subtraction   # or: make, in the example folder
cd vision_examples/bin
./16_04_background_subtraction                   # the town-square video
./16_04_background_subtraction my_video.mp4      # any fixed-camera video
```

Four windows open:

- *1. Frame + detections*: the frame with a green box per object and the `Moving objects` counter.
- *2. Raw MOG2 mask (gray = shadow)*: the mask as it comes out of MOG2, with the foreground in white and the shadows in gray.
- *3. Cleaned foreground*: the mask without shadows, cleaned.
- *4. Learned background model*: the background the model has learned.

The space bar pauses and `q` or `ESC` quit. The video starts again when it ends, and the model keeps learning.

### What to look at

```
=== Background Subtraction (MOG2) ===
Video: ../../data/town_square.mp4
Press 'q' or ESC to exit, SPACE to pause
```

The rest is in the windows. Repeating the calls of the example outside it on the same video, and with the frames numbered from 0, the counter reads 0 objects at frame 1, 14 at 25, 42 at 75 and 24 at the last one, frame 340.

- **The counter does not count people.** It counts regions of more than 300 pixels: two people close together give one region, and a person split in two gives two. Besides, in the first frames the model is still learning.
- **The shadows cover more than the objects.** In window 2 gray is shadow (127) and white is foreground (255). In the last frame of the video, the mask has 95001 foreground pixels and 126526 shadow pixels. Without the threshold at 200, each person would drag theirs along and the silhouettes would merge.
- **Window 4 is the place to look** to see whether someone who stands still is being absorbed into the background.

### How it works

```cpp
cv::Ptr<cv::BackgroundSubtractorMOG2> cv::createBackgroundSubtractorMOG2(
    int history = 500, double varThreshold = 16,
    bool detectShadows = true);
```

The example uses the three default values:

- `history`: how many frames influence the model. Short means adapting quickly to lighting changes, but also that an object that stops is absorbed into the background and disappears.
- `varThreshold`: squared Mahalanobis distance above which a pixel is declared foreground. Raising it reduces the noise and thins the silhouettes.
- `detectShadows`: marks the shadows with the value 127. It costs computing time and forces a threshold above 127 (200 here) before using the mask, but it keeps each object from dragging its shadow along.

The model is used through a single method, which classifies the frame and updates the model at once:

```cpp
void cv::BackgroundSubtractor::apply(cv::InputArray image,
                                     cv::OutputArray fgmask,
                                     double learningRate = -1);
```

- `fgmask`: the mask, with 0 (background), 127 (shadow) and 255 (foreground).
- `learningRate`: with a negative value, the default, the rate is chosen automatically from `history`. With 0 the model freezes, which is useful to check what it has learned.

Then `cv::threshold` at 200 keeps the foreground, an opening removes the loose pixels and a closing fills the holes in the silhouettes (`cv::morphologyEx` with a 5 × 5 ellipse, chapter 11). `cv::findContours` with `cv::RETR_EXTERNAL` gives the outer contour of each region (chapter 8), and only those with an area of at least 300 pixels (`cv::contourArea`) get their box (`cv::boundingRect`). `getBackgroundImage` returns the learned background.

### Things to try

1. Lower `HISTORY` to 50. What happens to the people who stop for a while?
2. Call `apply` with `learningRate = 0` from frame 300 on. What happens when the video starts again?
3. Set `DETECT_SHADOWS` to `false`. How many boxes come out now, and how big?
4. Replace MOG2 with `cv::createBackgroundSubtractorKNN()`. Which mask is cleaner in this scene?

<a id="16_05"></a>
## 16_05 · Tracking with a Kalman filter

Code: [`16_05_kalman_tracking`](../../16_optical_flow_and_tracking/16_05_kalman_tracking/main.cpp)

Follows the mouse position, deliberately corrupted with 8-pixel Gaussian noise, with a constant-velocity Kalman filter. A key hides the target: with no measurements, the filter keeps predicting, which is the situation of an occlusion.

### Build and run

```bash
cmake --build vision_examples/build --target 16_05_kalman_tracking   # or: make, in the example folder
cd vision_examples/bin
./16_05_kalman_tracking
```

It reads no file. A black 800 × 600 window opens, *Kalman Tracking*, and the mouse has to be moved over it. The noisy measurement and its trail are drawn in red, and the filter estimate and its trail in green, with the last 100 points of each. The `h` key hides and shows the target again, `c` clears the trails and `q` or `ESC` quit.

### What to look at

```
=== Kalman Filter Tracking ===
Move the mouse over the window.
  h : toggle 'hidden' mode (predict without measurements)
  c : clear trails
  q/ESC : quit
```

Pressing `h` writes `Measurements suppressed (pure prediction)`, and pressing it again, `Measurements restored`.

- **Until the mouse enters the window there are no measurements.** The filter predicts from the center, with zero velocity, and the estimate does not move.
- **The green trail is smoother than the red one**: it is the smoothing of the book figure, which uses the same Q and a slightly smaller noise, 7 pixels of standard deviation on each axis instead of 8.
- **With `h`, the red trail freezes and the green one goes on.** With no measurements, the estimate moves in a straight line with the last estimated velocity, and drifts away from the mouse as soon as the mouse changes direction. When `h` is pressed again, the first correction pulls it back towards the measurement.

### How it works

```cpp
cv::KalmanFilter kf(int dynamParams, int measureParams,
                    int controlParams = 0, int type = CV_32F);
const cv::Mat & cv::KalmanFilter::predict(const cv::Mat & control = cv::Mat());
const cv::Mat & cv::KalmanFilter::correct(const cv::Mat & measurement);
```

In the constructor, `dynamParams` and `measureParams` are the dimensions of the state and of the measurement. Here, 4 and 2: position and velocity are estimated, (x, y, v<sub>x</sub>, v<sub>y</sub>), but only the position is measured. With no control, `controlParams` is 0. The rest of the model is set by assigning the member matrices of the filter:

- `transitionMatrix` (A): the motion model. For constant velocity, the position row adds the velocity, which amounts to taking Δt = 1 between iterations. The velocity is therefore measured in pixels per loop iteration.
- `measurementMatrix` (H): selects the position, the first two components of the state.
- `processNoiseCov` (Q): how much the model is distrusted. Here, 10⁻² on the diagonal, as in the book figure. Raising it lets the filter follow sharp maneuvers at the cost of less smoothing. Lowering it carries a greater risk: with 10⁻³ the filter trusts the straight line so much that, if the mouse goes around a circle every 6 seconds, the estimate falls behind and is more wrong than the measurement itself.
- `measurementNoiseCov` (R): how much the measurement is distrusted. Here, 64 on the diagonal, the variance of the noise added. The ratio between Q and R is the only tuning that matters, because it is what sets the Kalman gain.
- `errorCovPost` (P) and `statePost`: the initial uncertainty and state, the identity and the center of the window at rest.

The implementation detail that decides how the filter behaves is this: `predict()` is called **always**, in every iteration, and `correct()` only when there is a measurement. Calling `correct()` with the last available measurement during an occlusion anchors the filter to a fixed point and destroys precisely the property that was wanted.

### Things to try

1. Change Q to 1 and to 10⁻⁴. With which one does it follow sharp turns better? With which one does it smooth more?
2. Set R to 1, as if the sensor were very precise. Which trail looks like the red one now?
3. While the target is hidden, call `correct()` with the last measurement instead of not calling it. What does the estimate do?
4. Draw an ellipse with the position uncertainty (the first two diagonal components of `errorCovPre`). How does it grow while the target is hidden?

<a id="16_06"></a>
## 16_06 · Tracking by color and by filter

Code: [`16_06_object_tracking`](../../16_optical_flow_and_tracking/16_06_object_tracking/main.cpp)

Pits two of the families of trackers of the book against each other on the same object and the same video: CamShift, which knows only the color histogram of the target, and CSRT, which learns its appearance. Both start from the same box, and the example times them and measures how far apart their answers are, which is the only fair way to compare them.

### Build and run

```bash
cmake --build vision_examples/build --target 16_06_object_tracking   # or: make, in the example folder
cd vision_examples/bin
./16_06_object_tracking                          # pedestrians.avi, with the box on a person
./16_06_object_tracking --select                 # the object is picked with the mouse
./16_06_object_tracking my_video.mp4 --select    # any video
```

`cv::TrackerCSRT` lives in the `tracking` module of `opencv_contrib`, which on Ubuntu comes with the `libopencv-contrib-dev` package. Without it, the example does not build.

The default video is `pedestrians.avi`, not the town-square one: the town square is gray, and without hue CamShift has nothing to learn. The example skips the first 400 frames, takes the box at frame 400 and goes on up to frame 490: 90 frames. Those limits apply to any video, so one with fewer than 401 frames does not work without changing `START_FRAME`, and the default box, `[30 x 86 from (272, 200)]`, only makes sense on this one: with another video `--select` is needed. With that option the window *Select the object and press ENTER* opens first: drag the mouse and confirm with `ENTER` or the space bar. A region with a side under 5 pixels ends with `Error: invalid region`.

While tracking there are two windows: *CamShift (green) vs CSRT (red)*, with the rotated rectangle of CamShift in green and the CSRT box in red, and *CamShift back-projection*, the map CamShift works on. `q` or `ESC` stop early. At the end, the summary is written to the console and the program waits for a key.

### What to look at

```
=== Tracking: CamShift vs CSRT ===
Video: ../../data/pedestrians.avi
Initial box: [30 x 86 from (272, 200)] at frame 400
Press 'q' or ESC to stop early

Frames tracked: 90
CamShift: 0.892187 ms/frame
CSRT:     12.2657 ms/frame  (13.7479x slower)
CSRT reported a loss in 0 frames
Mean distance between the two centers: 88.5502 px
CamShift window: 2580 px2 at the start, 8519.15 px2 at the end (3.30199x)

CSRT pays far more per frame and stays on the person. CamShift is
nearly free, but its window goes to whatever shares the hue of the
box: here, the gravel pile next to the person. Look at the back-
projection window: whatever is bright in it is what CamShift believes
the object to be. Color is enough only when the color is rare in the
scene, which is exactly the assumption to check before choosing this
family of tracker.
Press any key to exit...
```

- **The times depend on the machine, and the rest does not.** In four runs, CamShift took between 0.88 and 0.90 ms per frame, including the conversion to HSV because only CamShift needs it, and CSRT between 11.7 and 12.5 ms, about fourteen times more. The distance and the area came out identical all four times.
- **CamShift abandons the person in less than ten frames.** Its window slides to the gravel pile behind, grows from 2580 to 8519 square pixels, 3.3 times, and never leaves it. The back-projection window shows why: whatever is bright in it is what CamShift believes to be the object. The jeans are the brightest, but the box also had warm hues, and the gravel and the brick wall share those. It is not a defect of the implementation but its assumption failing: color is enough when the color of the object is rare in the scene, and only then.
- **CSRT does not declare itself lost in any frame** and follows the person to the end. The two centers are 88.6 pixels apart on average.
- **The closing paragraph is written for the default video.** It is printed the same with `--select` or with another video, even when there is no gravel.

### How it works

The color model of the object is the histogram of its hue, with 30 bins, which `hueHistogram` computes with `cv::calcHist` (as in [05_01](05_histogram.md#05_01)) and normalizes to [0, 255]. A `cv::inRange` mask leaves out the pixels with saturation under 60 or brightness outside [40, 250]: their hue is numerical noise and poisons the model. In every frame, the histogram is read backwards:

```cpp
void cv::calcBackProject(const cv::Mat * images, int nimages,
                         const int * channels, cv::InputArray hist,
                         cv::OutputArray backProject, const float ** ranges,
                         double scale = 1, bool uniform = true);
```

- `images`, `nimages`, `channels`: the frame in HSV and channel 0, the hue, which is the one that changes least with the lighting.
- `hist`: the histogram of the object.
- `backProject`: the image turned into a probability map. Each pixel is replaced by how often its hue appeared inside the object. It is one more histogram operation, of the family of chapter 5: the histogram of a region is used as a table that turns each level into the probability of belonging to it. The example applies the same saturation and brightness mask to it.
- `ranges`: the hue range, [0, 180).

CamShift climbs on that map:

```cpp
cv::RotatedRect cv::CamShift(cv::InputArray probImage, cv::Rect & window,
                             cv::TermCriteria criteria);
```

- `probImage`: the back-projection.
- `window`: the search window, which is both input and output. CamShift **modifies** it: besides moving it, it enlarges or shrinks it, which is precisely what `cv::meanShift` does not do.
- `criteria`: how many iterations are allowed per frame and at what minimum shift it stops. Here, 10 iterations or less than 1 pixel.
- It returns a `cv::RotatedRect`, with the size and angle of the object.

CSRT has the common interface of the `opencv_contrib` trackers: `cv::TrackerCSRT::create()` creates it, `init(frame, roi)` is called once and `update(frame, box)` in every frame, and it returns `false` when the tracker declares itself lost. Each half is timed with `cv::getTickCount`.

### Things to try

1. Run it with `--select` and box only the jeans of the same person. How much does the CamShift window grow now, and how far apart are the two centers on average? What has changed in the histogram?
2. Raise `S_MIN` to 120. Does what is bright in the back-projection change?
3. Replace `cv::CamShift` with `cv::meanShift`, which does not change the size of the window. What is the mean distance between the two centers now?
4. Raise `LAST_FRAME` to 560: the person walks out of the view at about frame 523. What do the two boxes do afterwards? Does CSRT detect it?

<a id="16_07"></a>
## 16_07 · Sensor fusion with an EKF

Code: [`16_07_ekf_fusion`](../../16_optical_flow_and_tracking/16_07_ekf_fusion/main.cpp)

Reproduces the experiment of the book figure on sensor fusion. A simulated robot drives once around a 20 × 10 m rectangle (60 m in 132 s) and three sensors measure its motion, each badly in its own way:

| Sensor | Rate | Measures | What goes wrong |
|---|---|---|---|
| Wheels | 50 Hz | v, ω | 2 % scale error, slip in the turns, a small bias in ω |
| Gyroscope | 100 Hz | ω | a constant bias left after calibration |
| Visual odometry | 10 Hz | v, ω | no bias, but no data for 15 s (a textureless corridor) |

The example runs the same extended Kalman filter four times with different sensors and prints how far each estimate ends from the truth.

### Build and run

```bash
cmake --build vision_examples/build --target 16_07_ekf_fusion   # or: make, in the example folder
cd vision_examples/bin
./16_07_ekf_fusion                             # with the 15 s gap in the visual odometry
./16_07_ekf_fusion --no-gap                    # visual odometry the whole way
./16_07_ekf_fusion --seed=3 --output=fusion.png
```

No input files: the example builds its own data. `--seed` changes the seed of the simulated noise (7 by default), and `--output` also saves the drawing to an image. With an extension that is not an image format, the program says so and exits with an error. A window shows the four trajectories from above, together with the true one, and any key closes it.

### What to look at

```
Route: 60 m in 132 s; visual odometry lost between 75 and 90 s

Sensors                          final error       heading     gyro bias
wheels                                6.08 m       32.68 deg
wheels + gyro                         2.47 m       13.27 deg
all three, bias as noise              2.09 m       11.74 deg
all three, bias in the state          0.36 m        2.79 deg        0.0014  (true 0.0015)
```

- **Wheels alone** drift the most: every turn adds its heading error, and a wrong heading bends everything after it.
- **Adding the gyroscope** fixes the turns, but its bias, integrated over two minutes, still turns the heading.
- **Adding visual odometry with the bias treated as noise barely helps.** The gyroscope speaks ten times as often as the camera, so the filter ends up believing it. This is the lesson of the book's box *The filter only corrects what it models*.
- **With the bias in the state** the visual odometry tells the filter how much the gyroscope is off, the filter estimates the bias (last column) and keeps using that estimate through the 15 s without visual data.

The numbers are not those of the book figure (the random noise differs), but the order and the size of the differences are.

### How it works

- `FusionEKF::predict` propagates the state (x, y, θ, v, ω) with the full nonlinear motion model and the covariance with its Jacobian `A`: that is all that makes it an *extended* Kalman filter.
- Each `Sensor` carries its own `H` (a selection matrix: which state components it measures), its own `R` and its own data. The main loop predicts at every step and corrects only with the measurements that have arrived at that step. Sensors at different rates need nothing else.
- With the bias in the state, `correct` adds a column to `H` that is 1 only for the gyroscope, which measures ω + b.
- The `R` of the wheels is the error to expect from them, slip included, not the noise of the encoders (the standard deviation in `R_WHEEL_W` is twenty times that of the simulated noise).

The filter is written with `cv::Mat` instead of `cv::KalmanFilter`, which is meant for linear models, and its correction is the equation of the book line by line:

```cpp
const cv::Mat S = H * P_ * H.t() + s.R;
const cv::Mat K = P_ * H.t() * S.inv(cv::DECOMP_CHOLESKY);
x_ += K * (z - H * x_);
P_ = (cv::Mat::eye(n_, n_, CV_64F) - K * H) * P_;
```

`S` is symmetric and positive definite, which is why it is inverted with `cv::DECOMP_CHOLESKY`, faster than the general inversion.

### Things to try

1. Set `R_WHEEL_W` to the true noise of the simulation (0.01) and run again. Which estimate gets worse, and why does the filter not notice?
2. Remove the visual odometry from the last run. Can the filter still estimate the bias? What sensor would be needed?
3. Make the gap longer (`GAP_END`) and plot the final error of the last run against its length. Compare with the wheels-and-gyro run.
4. Add a fourth sensor that measures the absolute position every 10 s (a GPS), with its own `H`. What happens to the drift?
5. Run it with `--no-gap`, and repeat with several values of `--seed`, with the gap and without it. Does the last row always improve when the visual odometry is there the whole way?

---

[Guide index](README.md) · [Versión en español](../es/16_optical_flow_and_tracking.md)
