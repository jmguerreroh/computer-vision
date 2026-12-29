# Chapter 18 · Deep learning

[Versión en español](../es/18_deep_learning.md) · [Guide index](README.md)

Lab guide for chapter 18 of the book. Each section covers one example of the [`18_deep_learning`](../../18_deep_learning/) folder: what it does, how to run it, what output to expect, how it works and what to try next. The commands are written from the root of the repository, with the examples already configured as the [installation guide](installation.md) explains.

The four examples run an already trained network on the CPU, with OpenCV's `dnn` module, and that network does not come with the repository. The build downloads or exports it the first time it builds each example, so **the first build needs internet access**, and 18_02 and 18_03 also need Python packages (paragraph *Deep learning models (chapter 18, optional)* of the [installation guide](installation.md#models)). If something is missing, the build warns and finishes anyway, and the example itself reports the missing model when you run it. The models end up in `data/models/`. If you build with `make` in the example's folder, the model is not fetched for you: run `bash download_model.sh` in that folder first. Inference times change from one machine to another, and with the load of the same machine, so they are given here as orders of magnitude.

| Example | What it does | Book section |
|---------|--------------|--------------|
| [18_01](#18_01) | Detects objects in a video with YOLOv4-tiny, in Darknet format | *YOLO* |
| [18_02](#18_02) | Does the same with YOLO11n exported to ONNX (needs OpenCV 4.9 or later) | *Modern versions: YOLO11* |
| [18_03](#18_03) | Gives every pixel one of the 21 PASCAL VOC classes with DeepLabV3 | *Semantic and instance segmentation* |
| [18_04](#18_04) | Estimates depth from a single image with MiDaS and compares it with the measured disparity | *Depth from a single image* |

<a id="18_01"></a>
## 18_01 · Detection with YOLOv4-tiny

Code: [`18_01_yolov4_darknet`](../../18_deep_learning/18_01_yolov4_darknet/main.cpp)

Loads YOLOv4-tiny in its original Darknet format (a `.cfg` with the architecture and a `.weights` with the weights) and runs it frame by frame on a video. Every frame goes through the same pipeline: prepare the input, run the network, keep the predictions above the confidence threshold, suppress the repeated boxes and draw the ones left.

### Build and run

```bash
cmake --build vision_examples/build --target 18_01_yolov4_darknet   # or: make, in the example's folder
cd vision_examples/bin
./18_01_yolov4_darknet                          # pedestrians.avi
./18_01_yolov4_darknet my_video.mp4             # any video
./18_01_yolov4_darknet ../../data/fruits.jpg    # an image (see below)
```

The first build downloads about 24 MB from `github.com/AlexeyAB/darknet` (`yolov4-tiny.cfg`, `yolov4-tiny.weights` and `coco.names`) into `data/models/yolov4/`, and for that it needs network access and `wget` or `curl`.

One window opens, *YOLO v4-tiny*, with each frame, the detected boxes, the label `class: XX%` of each one and, at the top left, the inference time of the network. `q` or `Esc` closes it, and otherwise the program ends when the video does. With a single image, the window waits for a key.

### What to look at

```
=== YOLO v4-tiny Object Detection ===
Input: ../../data/pedestrians.avi
Classes loaded: 80
Press 'q' or ESC to exit
```

- **The console only confirms that the model loaded.** Everything else is in the window. The time drawn there is that of the network, without the preparation or the post-processing, and on a desktop CPU it is in the order of a few tens of milliseconds per frame.
- **The boxes flicker.** Each frame is processed on its own, with no memory of the previous one, so a person whose confidence hovers around the threshold (0.5) shows up in some frames and vanishes in others. Following it from one frame to the next is another problem, tracking.
- **The labels of `coco.names` are Darknet's**, which differ from COCO's in a few classes (`motorbike`, `aeroplane`, `sofa`, `tvmonitor`).

### How it works

`cv::dnn::readNetFromDarknet` reads the `.cfg` to build the layer graph and the `.weights` to fill it. The example asks for OpenCV's own engine on the CPU (`DNN_BACKEND_OPENCV`, `DNN_TARGET_CPU`).

The input is prepared with a single call:

```cpp
cv::Mat cv::dnn::blobFromImage(
    cv::InputArray image, double scalefactor = 1.0,
    const cv::Size & size = cv::Size(), const cv::Scalar & mean = cv::Scalar(),
    bool swapRB = false, bool crop = false, int ddepth = CV_32F);
```

- `scalefactor` and `mean`: the normalization the model expects. Here, `1/255` and a zero mean, which bring the values to [0, 1]. Getting it wrong raises no error: the network runs all the same and returns meaningless detections.
- `size`: the input resolution of the network, 416 × 416 for YOLOv4-tiny. The image is resized, so the boxes have to be taken back to the original coordinates afterwards.
- `swapRB`: swaps the red and blue channels. OpenCV works in BGR and the network was trained in RGB.
- `crop`: with `false`, the image is stretched to the input size without cropping, even if its aspect ratio changes.
- It returns a 4-dimensional tensor, [1, 3, 416, 416].

`net.forward(outputs, out_names)` asks for the output of the two detection heads, the layers `getUnconnectedOutLayersNames()` returns: a 13 × 13 grid and a 26 × 26 one, with three anchors per cell. Each row of each output is one prediction of 85 values: the box (center, width and height, normalized to [0, 1]), the objectness and the 80 class scores, which OpenCV hands over already multiplied by the objectness. `postprocess` finds with `cv::minMaxLoc` the class with the highest score in each row, keeps the rows above `CONF_THRESHOLD` (0.5) and turns their boxes into pixels. Then it removes the repeated boxes:

```cpp
void cv::dnn::NMSBoxes(
    const std::vector<cv::Rect> & bboxes, const std::vector<float> & scores,
    const float score_threshold, const float nms_threshold,
    std::vector<int> & indices, const float eta = 1.f, const int top_k = 0);
```

- `bboxes` and `scores`: the candidate boxes and their confidence, in the same order.
- `score_threshold`: discards unreliable boxes first. Here it is the same `CONF_THRESHOLD`, so it removes nothing that was not already removed.
- `nms_threshold`: the IoU threshold (0.4 here). If two boxes overlap more than that, the one with the higher confidence stays.
- `indices`: the indices of the surviving boxes, the only ones drawn.
- `eta` and `top_k`: an adaptive IoU threshold and a cap on the number of boxes, which the example leaves at their defaults.

The suppression runs over all the boxes together, regardless of class: a box of one class can remove a box of another class that overlaps it a lot. The color of each box comes from a formula on the class number, so a class always gets the same color.

### Things to try

1. Lower `CONF_THRESHOLD` to 0.25, the one of [18_02](#18_02), and raise it to 0.7. Which detections appear or disappear?
2. Set `NMS_THRESHOLD` to 0.1 and to 0.9. In which case do you see duplicated boxes on the same person, and in which is one of two crossing people lost?
3. Change the input to 320 × 320 and to 608 × 608 (multiples of 32). How do the time and the detections of the small people in the background change?
4. Make the loop wait for a key when the input has a single frame, as [18_03](#18_03) does with `cap.get(cv::CAP_PROP_FRAME_COUNT)`. What does it detect in `fruits.jpg` then?

<a id="18_02"></a>
## 18_02 · Detection with YOLO11

Code: [`18_02_yolo_ultralytics`](../../18_deep_learning/18_02_yolo_ultralytics/main.cpp)

Does the same as [18_01](#18_01) with a model of another generation: YOLO11n, by Ultralytics, exported to ONNX and loaded with `cv::dnn::readNetFromONNX`. OpenCV only runs the network: training and export happen elsewhere, with the tools of whoever makes the model. What changes from 18_01 is the shape of the output.

### Build and run

```bash
pip install --user --break-system-packages ultralytics onnx onnxruntime onnxslim   # once
cmake --build vision_examples/build --target 18_02_yolo_ultralytics   # or: make, in the example's folder
cd vision_examples/bin
./18_02_yolo_ultralytics                          # pedestrians.avi
./18_02_yolo_ultralytics my_video.mp4             # any video
```

The model is not downloaded ready-made: the first build runs `export_model.py`, which downloads the YOLO11n weights (`yolo11n.pt`) from Ultralytics, exports them to `data/models/yolo11/yolo11n.onnx`, writes `coco.names` and deletes the `.pt`. It needs network access and the four Python packages of the first line. Without them, the build warns and skips the export. The `ultralytics` package and the YOLO11 weights are under **AGPL-3.0**, not MIT like this repository: whoever ships them in a product or service must comply with that license or get Ultralytics' commercial one.

**It needs OpenCV 4.9 or later.** Older versions cannot read the `Split` node of YOLO11's attention block, and `readNetFromONNX` fails.

With an OpenCV that supports it, the window *YOLO11 (Ultralytics)* opens, with the boxes and the network time preceded by `YOLO11n:`. The keys and the behavior with single images are those of [18_01](#18_01).

### What to look at

With OpenCV 4.6, the program never gets to open the window:

```
[ERROR:0@0.046] global ./modules/dnn/src/onnx/onnx_importer.cpp (1018) handleNode DNN/ONNX: ERROR during processing node with 2 inputs and 3 outputs: [Split]:(onnx_node!/model.10/m/m.0/attn/Split) from domain='ai.onnx'
Error: cannot load ../../data/models/yolo11/yolo11n.onnx
The file is there, so this is almost certainly the OpenCV version: YOLO11 needs >= 4.9 and you have 4.6.0
```

With OpenCV 4.9 or later, the console shows the same header as 18_01 with one more line, `Model: yolo11n.onnx (nano)`, and the rest is in the window.

- **The error tells the two possible causes apart.** `readNetFromONNX` does not return an empty network but throws an exception, and the example checks whether the file exists: if it does, the problem is the OpenCV version, and if not, the model still has to be exported.
- **The thresholds are more permissive than those of 18_01**: confidence 0.25 and suppression at IoU 0.45, against 0.5 and 0.4. Look at the low-confidence boxes that survive and at whether they are real objects.
- **Compare the time per frame with that of 18_01.** YOLO11n has fewer parameters than YOLOv4-tiny, but that alone does not say which of the two is faster (the book leaves it as an exercise).

### How it works

Loading goes inside a `try`, because `readNetFromONNX` throws an exception if it cannot read the model:

```cpp
cv::dnn::Net cv::dnn::readNetFromONNX(const cv::String & onnxFile);
```

- `onnxFile`: the path of the `.onnx`, which holds the architecture and the weights in a single file.
- It returns the network, ready for `setInput` and `forward`.

The input is prepared with `cv::dnn::blobFromImage` as in [18_01](#18_01), with `1/255`, `swapRB` and no mean, but at 640 × 640. The image is stretched to that size without keeping its aspect ratio, so width and height need different scale factors (`x_scale`, `y_scale`) to take the boxes back to the original image. Ultralytics, in Python, pads the image with bands to keep the aspect ratio (letterboxing), and that is why its confidences can differ slightly from those of this example.

The output is a single tensor of [1, 84, 8400]: 8400 predictions, one per cell of the three grids, and for each one four box values and the 80 class scores, with no objectness. `postprocess` reorganizes it as [84, 8400] with `reshape` and transposes it to [8400, 84] so that each row is one prediction. From there on everything is as in 18_01: the best class of each row with `cv::minMaxLoc`, the confidence threshold, the conversion to pixels (the boxes already come in pixels of the 640 × 640 input, not normalized) and `cv::dnn::NMSBoxes`.

### Things to try

1. Run 18_01 and 18_02 on the same video. Which one takes longer per frame on your machine, and do they detect the same objects?
2. Raise `CONF_THRESHOLD` to 0.5, the one of 18_01. Which boxes disappear?
3. Replace the stretching with letterboxing: resize keeping the aspect ratio, pad up to 640 × 640 and correct the boxes. Do the confidences change?
4. Export `yolo11s.pt` instead of `yolo11n.pt` (in `export_model.py`, and the path in `main.cpp`). How much longer does it take, and what does it detect that it did not before?

<a id="18_03"></a>
## 18_03 · Semantic segmentation

Code: [`18_03_semantic_segmentation`](../../18_deep_learning/18_03_semantic_segmentation/main.cpp)

Runs DeepLabV3 with a MobileNetV3 backbone, exported from `torchvision` to ONNX, on an image or a video. The network does not return boxes but a score per class and per pixel, and the label of each pixel is the class with the highest score. The result is colored with the PASCAL VOC palette and blended with the photo.

### Build and run

```bash
pip install --user --break-system-packages torch torchvision onnxscript   # once
cmake --build vision_examples/build --target 18_03_semantic_segmentation   # or: make, in the example's folder
cd vision_examples/bin
./18_03_semantic_segmentation                          # football_player.png
./18_03_semantic_segmentation ../../data/pedestrians.avi     # a video, frame by frame
./18_03_semantic_segmentation my_photo.jpg             # any image
```

As in [18_02](#18_02), the model is exported locally: the first build runs `export_model.py`, which downloads the DeepLabV3-MobileNetV3 weights from `torchvision`, exports them to `data/models/deeplabv3/deeplabv3_mobilenetv3.onnx` with a fixed 384 × 384 input and writes `voc.names`. It needs network access and the packages of the first line. The export has been tested with torch 2.3.1 and 2.14. Since torch 2.5, `torch.onnx.export` accepts a `dynamo` argument, and since 2.9 the dynamo exporter is the default; whenever the argument exists the script asks for the legacy exporter, because the dynamo one produces a graph that OpenCV's ONNX importer cannot read.

Two windows open, reduced to at most 800 pixels a side: *Semantic segmentation (DeepLabV3)*, the photo with the mask on top and a legend with the classes present, and *Label map*, the colored labels alone. With an image, any key closes them. With a video, `q` or `Esc`.

### What to look at

```
=== Semantic segmentation with DeepLabV3 ===
Input: ../../data/football_player.png   Classes: 21
Press 'q' or ESC to exit

Inference: 74 ms
  background   82.2 %
  person       17.8 %

Every pixel carries one label, so two objects of the same class
melt into a single region: that is the line between semantic and instance
segmentation.
```

- **Background is one more class**, and usually the largest: here, 82 % of the image. Only the classes covering at least 0.5 % are listed.
- **The players come out as a person and the ball stays in the background**, because none of the network's 21 classes covers it: whatever has no class is background.
- **A region is not a person.** With one label per pixel there is no way of telling how many people there are, only which pixels belong to a person: the four people in the photo form a single region. Separating them is instance segmentation.
- **The time is only that of `forward`**, and it includes the internal set-up of the network, because it is the first time it runs. It goes from a few tens of milliseconds on an idle desktop CPU to slightly over a hundred with a busy machine (here, between 60 and 131 ms over several runs).

### How it works

`makeBlob` prepares the input with `cv::dnn::blobFromImage` (signature in [18_01](#18_01)):

```cpp
cv::Mat blob = cv::dnn::blobFromImage(frame, 1.0 / 255.0, cv::Size(384, 384),
                                      MEAN * 255.0, true, false);
for (int c = 0; c < 3; ++c) {          // the division by the standard deviation
  cv::Mat plane(384, 384, CV_32F, blob.ptr<float>(0, c));
  plane /= STD[c];
}
```

- `blobFromImage` computes `scalefactor · (pixel − mean)`, which covers the `1/255` and the subtraction of the ImageNet mean (multiplied by 255 because it is subtracted before scaling), but it has no per-channel standard deviation.
- The `torchvision` models were trained with the ImageNet normalization, so that division is done by hand on the three planes of the tensor, which in the NCHW layout are three consecutive blocks of 384 × 384 values. Forgetting it raises no error: it returns meaningless masks.

`net.forward()` returns a 1 × 21 × 384 × 384 volume, one score per class and per pixel. `argmaxPerPixel` turns it into a label image without visiting the pixels one by one: it starts from channel 0 as the best score and, for each of the other 20, marks with `cv::compare` where it beats it, copies its score there and writes its class number. That is 21 passes over the image.

The label map is taken back to the size of the image with `cv::resize` and `cv::INTER_NEAREST` interpolation, the only acceptable one for labels: interpolating linearly between class 7 and class 15 would invent class 11, which has nothing to do with either. Then each label is replaced by its color in the PASCAL VOC palette, which `vocPalette` generates the way the dataset defines it, interleaving the bits of the class number, and `cv::addWeighted` blends the mask (weight 0.55) with the photo.

### Things to try

1. Remove the division by the standard deviation. What happens to the mask, and why does the program raise no error?
2. Run it on `pedestrians.avi`. How long does the first frame take compared with the next ones?
3. Replace `cv::INTER_NEAREST` with `cv::INTER_LINEAR` when resizing the labels. Which classes appear on the borders of the people?
4. Count the connected components of the `person` mask with `cv::connectedComponents`. How many come out on `football_player.png`, and would that be enough to count people?

<a id="18_04"></a>
## 18_04 · Monocular depth with MiDaS

Code: [`18_04_monocular_depth`](../../18_deep_learning/18_04_monocular_depth/main.cpp)

Runs MiDaS v2.1 small, a network trained to guess depth from one image, on the left image of the Middlebury Aloe pair, and compares its answer with the disparity measured for that pair, the same reference chapter 15 uses to grade the stereo algorithms.

### Build and run

```bash
cmake --build vision_examples/build --target 18_04_monocular_depth   # or: make, in the example's folder
cd vision_examples/bin
./18_04_monocular_depth                          # Aloe at half size, as in the book
./18_04_monocular_depth --scale=1                # full size
./18_04_monocular_depth football_player.png --gt=         # any image, without a reference
```

The first build downloads about 66 MB: the ONNX model its authors publish at `github.com/isl-org/MiDaS` (release v2_1), under the MIT license. Nothing is exported locally, so the file is the same on every machine, and it loads with OpenCV 4.6 and later. If the build had no network, run `bash download_model.sh` in the example's folder.

Options: `--gt`, the measured disparity (8-bit, 0 where unknown), empty to skip the comparison, and `--scale`, the factor applied to the image and the disparity (0.5 by default). One window opens, *Monocular depth (MiDaS)*, with the image and the network output on top and, if there is a reference, the measured disparity, the fitted output and the error below. Any key closes it.

### What to look at

```
Image 641 x 555, inference 40 ms on the CPU
Network output between 168 and 885: larger is closer, and there are no units

Fitted against the reference: disparity = 0.0565 * output + 9.76
Error after the fit: mean 7.51 px, median 4.84 px, 57.3 % of the pixels above 3 px
(the fit used the reference itself, which a real system cannot do:
 the scale has to come from another sensor or a known object)

Press any key to quit.
```

OpenCV 4.6 adds before each file a `[ WARN ] ... findFile` line saying where it found it. It is not an error. The 40 ms are from an idle desktop CPU: with a busy machine, the same program gave between 101 and 127 ms. The time is measured on the second pass, because the first one includes the set-up of the network.

- **The output has no units.** It is a relative inverse depth: larger means closer, and the true disparity is `s · output + t` for some `s` and `t` the image cannot tell. One photograph of a model and one of a building can look the same.
- **The fit cheats on purpose.** `s` and `t` are fitted against the reference itself, which a real system cannot do. Even so, the error is several times that of the stereo matcher of chapter 15 (1.02 px at this size). In exchange the network answers in *every* pixel, textureless ones included.
- **The error is measured in disparity pixels, which grow with the image.** With `--scale=1` (1282 × 1110) the fit gives a mean error of 15.95 px and a median of 11.15 px, and 81.7 % of the pixels are above 3 px.
- In the error panel, look where the error concentrates: thin leaves, depth discontinuities, and the background behind the plant.

### How it works

The model is loaded with `cv::dnn::readNetFromONNX` (signature in [18_02](#18_02)) inside a `try`, because it throws an exception if the file is not there, and the example answers by explaining how to download it.

- `makeBlob` does the normalization MiDaS expects (RGB, [0, 1], ImageNet mean and standard deviation) by hand, because `blobFromImage` has no per-channel standard deviation: it converts to RGB, scales to [0, 1], resizes to 256 × 256 with bicubic interpolation, subtracts the mean and divides by the standard deviation, and only then packs it into NCHW with `blobFromImage`. It is the same preparation as [18_03](#18_03), in another order.
- `net.forward()` returns a 1 × 256 × 256 map, resized back to the image.
- The measured disparity is reduced with `cv::INTER_NEAREST`, so that no values are invented next to the unknown (0) pixels, and multiplied by the scale, because disparity grows with the size of the image.
- `fitScaleShift` solves the 2 × 2 normal equations of the least-squares line `reference ≈ s · prediction + t`, only over the pixels with a reference.

### Things to try

1. Run it on `football_player.png` or on a photo of your own with `--gt=`. Is the order of the depths (what is in front of what) right? Where does it fail?
2. Fit only `s` (no shift) and compare the error. Why does the shift matter?
3. Instead of the full reference, fit `s` and `t` with only 20 random pixels of it, as if they came from a sparse sensor (a LiDAR). How much worse is it?
4. Time the first `forward()` too, the one the code discards. How much longer does it take than the second, and would every frame of a video pay that cost?

---

[Guide index](README.md) · [Versión en español](../es/18_deep_learning.md)
