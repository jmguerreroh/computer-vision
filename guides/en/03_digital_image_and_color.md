# Chapter 3 · The digital image and color

[Versión en español](../es/03_digital_image_and_color.md) · [Guide index](README.md)

Guide to the examples of chapter 3 of the book. Each section covers one example of the [`03_digital_image_and_color`](../../03_digital_image_and_color/) folder: what it does, how to run it, what output to expect, how it works and what to try next. The commands are written from the root of the repository, with the examples already configured as the [installation guide](installation.md) explains.

| Example | What it does | Book section |
|---------|--------------|--------------|
| [03_01](#03_01) | Reads an image, prints its size and type and shows it in a window | *`cv::Mat`: the image data structure* |
| [03_02](#03_02) | Converts an image to gray, HSV, L\*a\*b\* and YCrCb and shows the HSV channels | *Color spaces* |
| [03_03](#03_03) | Shows that `=` shares the pixels, that `clone()` copies them and that an ROI is a view | *Memory management and regions of interest* |
| [03_04](#03_04) | Reads pixels with `at<>`, with `cv::split` and with row pointers, and times a full traversal | *Pixel access* |
| [03_05](#03_05) | Reads a video or the camera frame by frame, converts it to HSV and saves it | *Examples* |

<a id="03_01"></a>
## 03_01 · Reading and displaying an image

Code: [`03_01_read_image`](../../03_digital_image_and_color/03_01_read_image/main.cpp)

Reads an image from disk, checks that it was read correctly, prints its size, number of channels and type to the console, and shows it in a window until a key is pressed. It is the skeleton almost every example in the book repeats.

### Build and run

```bash
cmake --build vision_examples/build --target 03_01_read_image   # or: make, in the example folder
cd vision_examples/bin
./03_01_read_image                  # starry_night.png
./03_01_read_image my_photo.jpg     # any image
./03_01_read_image --help           # the arguments it accepts
```

A single window opens, *Original Image - BGR*, with the image reduced to 800 pixels on its long side. Any key closes it and ends the program.

### What to look at

```
Image loaded successfully:
  - Dimensions: 1405 x 1120 pixels
  - Channels: 3 (BGR)
  - Data type: CV_8UC3

Press any key to close the window...
```

- **Width comes before height.** `1405 x 1120` is `cols x rows`, the (x, y) order of the image. Accessing a pixel, on the other hand, takes the row first, as [03_04](#03_04) shows.
- **`CV_8UC3` reads as the book explains**: 8 bits per channel, unsigned integers (`U`) and three channels, in B, G, R order. It is printed by `cv::typeToString`, which turns the numeric constant of `image.type()` into text.
- **A missing file does not make `cv::imread` fail.** With `./03_01_read_image no_such_file.png` the read returns an empty image, OpenCV prints a warning and it is the program itself that detects the error and exits:

  ```
  [ WARN:0@0.000] global ./modules/core/src/utils/samples.cpp (61) findFile cv::samples::findFile('no_such_file.png') => ''
  [ WARN:0@0.002] global ./modules/imgcodecs/src/loadsave.cpp (239) findDecoder imread_(''): can't open/read file: check file path/integrity
  Error: Could not load image from: no_such_file.png
  Please verify the file exists and the path is correct.
  ```

### How it works

Reading is a single call:

```cpp
cv::Mat cv::imread(const cv::String & filename, int flags = cv::IMREAD_COLOR);
```

- `filename`: path to the file. If it does not exist or the format is not valid, `cv::imread` throws no exception: it returns an empty `cv::Mat`. That is why `image.empty()` must be checked before using the image. The example passes the path through `cv::samples::findFile`, which looks for it from the working directory and returns an empty string if it cannot find it (the first line of the warning above).
- `flags`: the read mode. `cv::IMREAD_COLOR` (the default) always returns three BGR channels, even if the file is gray. `cv::IMREAD_GRAYSCALE` returns a single channel, and `cv::IMREAD_UNCHANGED` keeps whatever the file holds, alpha channel included.

Displaying it takes two calls, which in OpenCV always go together:

```cpp
void cv::imshow(const cv::String & winname, cv::InputArray mat);
int cv::waitKey(int delay = 0);
```

- `winname`: the window name, which is also its identifier. Two calls with the same name draw in the same window, and with different names two windows open.
- `mat`: the image. It is interpreted according to its type, and there is a trap here: if it is floating point, OpenCV multiplies the values by 255, assuming they lie in [0, 1], so a `CV_32F` image with values from 0 to 255 looks completely white. That is why floating-point results are normalized before being shown.
- `delay`: how many milliseconds to wait for a key press. With 0 the wait is indefinite.
- `cv::waitKey` returns the code of the key pressed, or −1 if the time runs out with no key. This gives the usual way of ending a video loop, `if (cv::waitKey(30) == 27) break;`, where 27 is the Esc key ([03_05](#03_05)).

`cv::imshow` only gets the image ready: it is `cv::waitKey` that handles the events of the graphical interface and makes the window paint. A program that calls `cv::imshow` and ends without going through `cv::waitKey` shows no window at all, and gives no error that would point to the cause.

The window does not receive the original image but the reduced copy made by `fitToScreen`, because an image 1405 pixels wide does not fit comfortably on a normal screen. The figures on the console are those of the full-size image.

### Things to try

1. Replace `cv::IMREAD_COLOR` with `cv::IMREAD_GRAYSCALE`. What does it print now for `Channels` and `Data type`? Is the `(BGR)` label the program prints next to them still true?
2. Read a PNG with transparency using `cv::IMREAD_UNCHANGED`. How many channels does it have, and what type does `cv::typeToString` print?
3. Remove the final `cv::waitKey(0)`. Does the window show up at all?
4. Convert the image to `CV_32F` with `image.convertTo(f, CV_32F)` and show `f`. What do you see? And if you pass a scale factor of `1.0 / 255`?

<a id="03_02"></a>
## 03_02 · Color space conversion

Code: [`03_02_color_spaces`](../../03_digital_image_and_color/03_02_color_spaces/main.cpp)

Converts a color image to gray, HSV, L\*a\*b\* and YCrCb, that is, it goes through the color spaces of the chapter in code. It shows each conversion as it is, then the three HSV channels separately and, finally, the image rebuilt by converting HSV back to BGR.

### Build and run

```bash
cmake --build vision_examples/build --target 03_02_color_spaces   # or: make, in the example folder
cd vision_examples/bin
./03_02_color_spaces                  # color_wheel_rgb.png
./03_02_color_spaces my_photo.jpg     # any color image
```

Nine windows open: *Original (BGR)*, *Grayscale*, *HSV*, *LAB*, *YCrCb*, *HSV - Hue*, *HSV - Saturation*, *HSV - Value* and *BGR (converted back from HSV)*. This example does not reduce the images for the screen: `color_wheel_rgb.png` is 972 × 972, but a large photograph opens nine full-size windows. Any key closes them all.

### What to look at

```
Image loaded: 972x972 pixels
Original color space: BGR (3 channels)

Displaying:
  - Original BGR image
  - Grayscale conversion
  - HSV color space (+ individual H, S, V channels)
  - LAB color space
  - YCrCb color space
  - BGR reconstructed from HSV

Press any key to exit...
```

The console only lists the windows: what there is to see is in them. `color_wheel_rgb.png` is the color wheel of the chapter's figures: twelve sectors, one per hue, and five rings that lose saturation towards the center, on a white background. The values below were checked separately, reading the image and converting it as the program does.

- **The *HSV* window does not show HSV colors.** `cv::imshow` always takes three channels as B, G, R, so it paints H as blue, S as green and V as red. The white background, for instance, is H = 0, S = 0 and V = 255, which is why it comes out pure red. The same goes for *LAB* and *YCrCb*.
- **Hue is an angle, not a brightness.** In *HSV - Hue* red is 0, yellow 30, green 60, cyan 90, blue 120 and magenta 150: OpenCV stores the angle divided by 2 so that it fits in 8 bits, and no pixel goes above 179. The twelve sectors go in steps of 15, and the jump is next to red, between 165 and 0: neighboring colors with hues far apart. The five rings of a sector share its hue. The white background comes out black, like red, because without saturation hue is undefined and OpenCV sets it to 0.
- **The rings are saturation.** In *HSV - Saturation* they are, from the outside in, 255, 204, 153, 102 and 51, and the background is 0. *HSV - Value* comes out entirely white: V is the largest of the three channels, and all over the wheel, background included, one of them is 255.
- **In gray, green is much lighter than blue.** With the BT.601 weights the pure red of the outer ring gives 76, green 150 and blue 29: gray is not the mean of the three channels but a weighted sum that mimics the sensitivity of the eye.
- **The way back from HSV is not exact.** *BGR (converted back from HSV)* looks identical to the original, but with `color_wheel_rgb.png` 50 % of the pixels change, though only by one level. Storing hue in steps of 2 degrees and rounding each channel to 8 bits loses information.

### How it works

All the work is done by a single function:

```cpp
void cv::cvtColor(cv::InputArray src, cv::OutputArray dst,
                  int code, int dstCn = 0);
```

- `src`, `dst`: the input and output images. They may be the same `cv::Mat`, but the number of output channels is set by the code, not by the input.
- `code`: the conversion. The example uses `cv::COLOR_BGR2GRAY` (BT.601 weighting), `cv::COLOR_BGR2HSV` (H in [0, 180) so that it fits in 8 bits), `cv::COLOR_BGR2Lab` (also rescaled, as explained below), `cv::COLOR_BGR2YCrCb` and, for the way back, `cv::COLOR_HSV2BGR`. Another frequent code is `cv::COLOR_BGR2RGB`, which just swaps the B and R channels.
- `dstCn`: number of output channels. With 0, the default, it is deduced from the code.

In 8 bits, L\*a\*b\* does not come out with the values of its definition, where L\* goes from 0 to 100 and a\* and b\* can be negative: OpenCV stores L\* multiplied by 255/100, and a\* and b\* with 128 added. White is thus (255, 128, 128), and a pixel has no color when its last two channels are 128, not 0.

Since `cv::imshow` does not know which space the image it receives is in, inspecting a space means splitting its channels with `cv::split` and showing them one by one, each as a gray image, or converting it back to BGR:

```cpp
std::vector<cv::Mat> hsv_channels;
cv::split(hsv, hsv_channels);                        // [0] = H, [1] = S, [2] = V
cv::cvtColor(hsv, bgr_from_hsv, cv::COLOR_HSV2BGR);
```

### Things to try

1. Split and show the channels of L\*a\*b\* and YCrCb, as is done with HSV. Which channel of each looks like the *Grayscale* window?
2. Run it with `./03_02_color_spaces ../../data/rgb_circles.png`, three overlapping circles of pure red, green and blue. What hue do the areas where two overlap have, and why does the central one, where all three meet, look in *HSV - Hue* just like the red circle?
3. Replace `cv::COLOR_BGR2HSV` with `cv::COLOR_BGR2HSV_FULL` (and the way back with `cv::COLOR_HSV2BGR_FULL`). What changes in the hue window?
4. Convert with `cv::COLOR_RGB2HSV` instead of `cv::COLOR_BGR2HSV`, as if the image were RGB. What hue does the red sector get now?
5. Run it on `../../data/test_chart.png`, the book's test chart, and look channel by channel at the HSV wheel (row 1, column 3 of the chart) and the color chart (row 2, column 3). In which channel do the four skin tones of the third row of the color chart stand apart, and in which do they merge with the grays of the last row?

<a id="03_03"></a>
## 03_03 · Shallow copy and ROI

Code: [`03_03_mat_copy_roi`](../../03_digital_image_and_color/03_03_mat_copy_roi/main.cpp)

Shows visually the memory rules of `cv::Mat`. It draws a red circle on a copy made with `=` and a green one on a copy made with `clone()`, and checks which of the two reaches the original image. It then turns a central region of interest gray and shows that the change appears in the parent image.

### Build and run

```bash
cmake --build vision_examples/build --target 03_03_mat_copy_roi   # or: make, in the example folder
cd vision_examples/bin
./03_03_mat_copy_roi                  # starry_night.png
./03_03_mat_copy_roi my_photo.jpg     # any color image
```

Five numbered windows open, in the order in which the program fills them. Any key closes them.

### What to look at

```
Part 1: 'shared = original' copies the header, not the pixels.
        Drawing on 'shared' ALSO modified 'original' (see window).

Part 2: clone()/copyTo() duplicate the pixels.
        The green circle exists only in the clone.

Part 3: an ROI is a window into the parent's pixels.
        Desaturating the ROI modified the center of the original.

Memory layout:
  original.isContinuous(): true
  roi.isContinuous():      false
```

- **The red circle is in the original** (window 1), even though it was drawn on `shared`. Both variables point to the same pixels.
- **The clone has both circles** (window 2) and the original only the red one (window 3). `clone()` copies the image as it is at that moment, with the red circle already drawn, and what is painted on the clone afterwards does not go back to the original.
- **The center of the original comes out gray** (window 4), even though the conversion was done on `roi`. The crop in window 5 is gray too: it was cloned after the conversion.
- **The image is continuous and the ROI is not.** Each row of the ROI takes up the central half of a row of the parent image, so between the end of one ROI row and the start of the next there are pixels that do not belong to it.

### How it works

`shared = original` copies only the header (size, type, pointer to the pixels and reference counter). `clone()` allocates new memory and copies every pixel, and `copyTo()` does the same but reuses the memory of the destination if it already has the right size and type.

The region of interest is obtained by indexing the image with a rectangle:

```cpp
cv::Mat cv::Mat::operator()(const cv::Rect & roi) const;
```

- `roi`: the rectangle `cv::Rect(x, y, width, height)`, top-left corner and size. The example takes the center of the image: `cv::Rect(cols / 4, rows / 4, cols / 2, rows / 2)`.
- It returns a view that shares the pixels of the parent image: processing it modifies the image in place. `original(roi_rect).clone()` gives an independent copy.

To write into the ROI, the example converts it to gray and back to BGR onto itself:

```cpp
cv::cvtColor(roi, gray_roi, cv::COLOR_BGR2GRAY);
cv::cvtColor(gray_roi, roi, cv::COLOR_GRAY2BGR);  // writes into the ROI
```

The second call works because `roi` already has the size and type the output needs (three 8-bit channels), so OpenCV writes into its memory, which is that of the parent image. If the output needed another size or type, OpenCV would allocate new memory for `roi` and the link with the parent image would be lost without warning.

### Things to try

1. Convert the ROI to gray onto itself, `cv::cvtColor(roi, roi, cv::COLOR_BGR2GRAY)`, instead of the two steps of the example. Does the center of the original change now? Why?
2. Draw a circle on `independent2`, the copy made with `copyTo()`. Does it reach the original?
3. Print `original.step`, `roi.step` and `roi.cols * roi.elemSize()`. Which of the first two matches the third, and what does that have to do with `isContinuous()`?
4. Take an ROI of full rows, `cv::Rect(0, rows / 4, cols, rows / 2)`. Is it continuous?

<a id="03_04"></a>
## 03_04 · Pixel access

Code: [`03_04_pixel_access`](../../03_digital_image_and_color/03_04_pixel_access/main.cpp)

Reads the first pixels of an image in two ways, with `at<cv::Vec3b>` and by splitting the channels first with `cv::split`, shows each channel as a gray image and joins them again with `cv::merge`. Finally it adds up every pixel of the image with `at<>` and with row pointers (`ptr<>`) and times both traversals.

### Build and run

```bash
cmake --build vision_examples/build --target 03_04_pixel_access   # or: make, in the example folder
cd vision_examples/bin
./03_04_pixel_access                  # starry_night.png
./03_04_pixel_access my_photo.jpg     # any color image
```

Five windows open: the image (*Pixel Demo*), its three channels (*Blue Channel*, *Green Channel*, *Red Channel*) and the merged image (*Reconstructed Image*). Any key closes them.

### What to look at

```
Image loaded: 1405x1120 pixels
Channels: 3 (BGR format)

--- Method 1: Direct access with Vec3b ---
First 5 pixels (B G R):
  Pixel[0,0]: 68 42 29
  Pixel[1,0]: 91 52 35
  Pixel[2,0]: 64 46 35
  Pixel[3,0]: 53 24 19
  Pixel[4,0]: 58 28 20

--- Method 2: Split channels ---
Image split into 3 channels
First 5 pixels (B G R) from split channels:
  Pixel[0,0]: 68 42 29
  ...

--- Method 3: at<> vs ptr<> timing (full image sum) ---
  at<Vec3b>: 1.33577 ms
  ptr<Vec3b>: 1.28905 ms
  Same result? yes
  Rule of thumb: with -O2 both cost almost the same, so choose the
                 clearer one; without optimization, ptr<> is faster.
```

- **The label prints (x, y), but the call is `at(y, x)`.** The first five pixels are those of the first row, columns 0 to 4.
- **The first number is blue.** `68 42 29` is a dark blue, the sky in the top-left corner of the painting. Both methods give the same values, because `channels[0]` is the B channel.
- **With this build, `at<>` and `ptr<>` take almost the same time.** In four more runs both times stayed between 0.69 and 0.81 ms, with differences of a few hundredths and not always in favor of `ptr<>`. The examples are built with `-O2`: the compiler can move the row computation out of the inner loop, and the checks of `at<>` only exist in debug builds. The times change from one run to the next, and the sum always matches (`Same result? yes`).

### How it works

```cpp
_Tp & cv::Mat::at<_Tp>(int row, int col);
_Tp * cv::Mat::ptr<_Tp>(int row);
```

- `row`, `col`: the coordinates of the pixel, in the (y, x) order of a matrix. `ptr<>` takes only the row and returns a pointer to its first pixel.
- `_Tp`: the element type, which must match that of the image: `uchar` for gray, `cv::Vec3b` for 8-bit BGR. OpenCV does not convert: with the wrong type it reads bytes that do not belong to the pixel.

`at<>` computes the address of the pixel on every call, from the row, the column and the step between rows. `ptr<>` computes it once per row, and the inner loop walks over contiguous memory. The example traverses the whole image both ways, adds the three channels of every pixel into a 64-bit integer and times each traversal with `std::chrono::high_resolution_clock`.

`cv::split` separates a multi-channel image into a vector of single-channel images (`channels[0]` = B, `[1]` = G, `[2]` = R), and `cv::merge` does the opposite. In the channel windows, the lighter a pixel, the more of that color it has.

### Things to try

1. Build the example without optimization, `make CXXFLAGS="-std=c++17 -O0"` in its folder, and run it again. Does the difference between `at<>` and `ptr<>` change?
2. Add a third timer around `cv::sum(image)`. How long does it take compared with the two loops, and does it give the same sum?
3. Set `channels[2]` to zero before `cv::merge`. What color is the sky, and what color are the stars?
4. Replace `at<cv::Vec3b>` with `at<uchar>` in the first method, changing nothing else. What values does it print now for the five pixels?

<a id="03_05"></a>
## 03_05 · Video capture and processing

Code: [`03_05_video_capture`](../../03_digital_image_and_color/03_05_video_capture/main.cpp)

Opens a video file or the camera and processes the frames in a loop: read, convert to HSV, show and save. It is the skeleton of almost any real-time application.

### Build and run

```bash
cmake --build vision_examples/build --target 03_05_video_capture   # or: make, in the example folder
cd vision_examples/bin
./03_05_video_capture ../../data/pedestrians.avi      # a video file
./03_05_video_capture                           # the first camera (index 0)
```

Unlike the previous examples, the path does not go through `cv::samples::findFile`: it is opened as given, relative to the directory the program is launched from. Without an argument it opens the camera, and if there is none it prints `Error: Could not open video source` and exits.

Two windows open, *Original* and *HSV*. The `q` key (or Esc) quits, and `s` saves the current frame, unprocessed, as `frame_N.jpg`. The program also writes the HSV frames to `output.avi`. The files are created in the directory the program is launched from, and `output.avi` is overwritten on every run (with the whole of `pedestrians.avi` it takes about 75 MB).

### What to look at

```
Opening video file: ../../data/pedestrians.avi
Video properties:
  Resolution: 768x576
  FPS: 10

Press 'q' to quit, 's' to save current frame
End of video stream
Total frames processed: 795
```

- **`cv::waitKey` sets the pace.** At 10 frames per second, the loop waits 100 ms on every turn, on top of the time it takes to process the frame, so the 795 frames last about 80 s.
- **The end of the video is an empty frame.** Reading does not fail at the end: it returns an empty `cv::Mat`, and the program prints `End of video stream`. With the camera that end never comes, and you have to quit with `q`, which prints `User requested exit`.
- **`output.avi` is in false color.** The codec assumes the three channels are B, G and R, so the saved video looks like the *HSV* window, not like the original (the same as in [03_02](#03_02)).

### How it works

The key class is `cv::VideoCapture`, which opens a camera and a file alike:

```cpp
cv::VideoCapture cap;
cap.open(0);              // camera by index (0 = the first one)
cap.open("video.mp4");    // ... or a video file
cap >> frame;             // next frame, like cap.read(frame)
```

- The argument of `open` is the camera index or the path of the file. `cap.isOpened()` tells whether it could be opened.
- `cap.get(cv::CAP_PROP_FRAME_WIDTH)`, `cv::CAP_PROP_FRAME_HEIGHT` and `cv::CAP_PROP_FPS` give the size and the frame rate. Some cameras report 0 frames per second, and the example then uses 30 so as not to divide by zero.
- Each `cap >> frame` leaves the next frame in `frame`. An empty `frame` marks the end of the stream.

The output video is opened once, before the loop:

```cpp
cv::VideoWriter::VideoWriter(const cv::String & filename, int fourcc, double fps,
                             cv::Size frameSize, bool isColor = true);
```

- `filename`: the output file, here `output.avi`.
- `fourcc`: the codec, as four characters. Here, `cv::VideoWriter::fourcc('M', 'J', 'P', 'G')`, Motion JPEG, in which every frame is an independent JPEG.
- `fps`, `frameSize`: the frame rate and size of the video, the same as those of the input.
- `isColor`: whether the frames have three channels (the default) or one.

On every turn, `cv::waitKey(std::max(1, 1000 / static_cast<int>(fps)))` waits for as long as a frame lasts and returns the key pressed, if any. The division is an integer one, and above 1000 frames per second it gives 0: without the minimum of 1 ms, `cv::waitKey(0)` would wait for a key at every frame.

### Things to try

1. Save `frame` instead of `hsv` to `output.avi`. Does the original video show now?
2. Run it on `../../data/pedestrians.avi`. What frame rate does it report, and how many milliseconds does `cv::waitKey` wait on every turn?
3. Change the wait to `cv::waitKey(1)`. How fast does the video play now, and what does that depend on?
4. Save the video in gray: convert each frame with `cv::COLOR_BGR2GRAY` and open the `cv::VideoWriter` with `isColor = false`. What happens if you leave `isColor` as `true`?

---

[Guide index](README.md) · [Versión en español](../es/03_digital_image_and_color.md)
