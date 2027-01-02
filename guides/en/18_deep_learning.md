# Chapter 18 · Deep learning

[Versión en español](../es/18_deep_learning.md) · [Guide index](README.md)

Guide to the examples of chapter 18 of the book. Each section covers one example of the [`18_deep_learning`](../../18_deep_learning/) folder: what it does, how to run it, what output to expect, how it works and what to try next. The commands are written from the root of the repository, with the examples already configured as the [installation guide](installation.md) explains.

All the examples run on the CPU. [18_01](#18_01) trains a small network, which comes already trained in the repository. The other five use networks trained by others: four run them with OpenCV's `dnn` module, and [18_05](#18_05), the only one written in Python, with `ultralytics`. Those five networks do not come with the repository. The build downloads or exports them the first time it builds each example, so **the first build needs internet access**, and 18_03, 18_04 and 18_05 also need Python packages, installed as the [installation guide](installation.md#models) explains. If you do not have an NVIDIA card, install PyTorch from there before running the `pip` commands below: the version for the CPU takes up several GB less. If something is missing, the build warns and finishes anyway, and the example itself reports the missing model when you run it. The models end up in `data/models/`. If you build with `make` in the example's folder, the model is not fetched for you: run `bash download_model.sh` in that folder first. Inference times change from one machine to another, and with the load of the same machine, so they are given here as orders of magnitude.

| Example | What it does | Book section |
|---------|--------------|--------------|
| [18_01](#18_01) | Trains a small convolutional network with the digits of 17_04 and runs it from C++ | *Convolutional neural networks* and *Training* |
| [18_02](#18_02) | Detects objects in a video with YOLOv4-tiny, in Darknet format | *YOLO* |
| [18_03](#18_03) | Does the same with YOLO11n exported to ONNX (needs OpenCV 4.9 or later) | *Modern versions: YOLO11* |
| [18_04](#18_04) | Gives every pixel one of the 21 PASCAL VOC classes with DeepLabV3 | *Semantic and instance segmentation* |
| [18_05](#18_05) | Segments the object under a click with MobileSAM, with three masks per click (in Python) | *Transformers and foundation models* and *Foundation models* |
| [18_06](#18_06) | Estimates depth from a single image with MiDaS and compares it with the measured disparity | *Depth from a single image* |

<a id="18_01"></a>
## 18_01 · A CNN for digits

Code: [`18_01_cnn_digits`](../../18_deep_learning/18_01_cnn_digits/main.cpp) and [`train.py`](../../18_deep_learning/18_01_cnn_digits/train.py)

The only example of the chapter that trains a network. `train.py` trains a small convolutional network with PyTorch on the digits of [17_04](17_classical_ml.md#17_04) and exports it to ONNX. `main.cpp` loads it with `cv::dnn` and classifies with it the same test set as that example, so that the accuracies can be compared. The trained network, `data/digits_cnn.onnx` (228 KB), is in the repository: PyTorch is only needed to train it again.

### Build and run

```bash
cmake --build vision_examples/build --target 18_01_cnn_digits   # or: make, in the example folder
cd vision_examples/bin
./18_01_cnn_digits                                  # data/digits_cnn.onnx on data/digits.png
```

To train it yourself, in the folder of the example:

```bash
pip install --user --break-system-packages torch onnx opencv-python   # once
python3 train.py                                    # writes digits_cnn.onnx in the current folder
python3 train.py --no-regularization --out=no_reg.onnx    # without dropout or shifts
./18_01_cnn_digits --model=digits_cnn.onnx          # with the network just trained (after a make)
```

Training takes about 15 seconds on a desktop CPU. Other options of `train.py`: `--epochs` (30), `--batch` (32), `--lr` (0.001) and `--seed` (0). The C++ program opens one window, *Failures (truth as predicted)*, with the 40 failures the network was most sure about. Any key closes it.

### What to look at

Output of `python3 train.py`:

```
Digits: 2000 for training, 500 for validation, 2500 for test
Parameters of the network: 56714
epoch   training loss   validation loss   validation accuracy
    1          2.0880            1.3402                68.8 %  *
    2          1.1240            0.6324                82.4 %  *
    3          0.7481            0.3929                89.8 %  *
...
   20          0.1655            0.0998                97.2 %  *
...
   29          0.1332            0.1133                96.4 %
   30          0.1225            0.1072                97.0 %
Kept: epoch 20, the lowest validation loss (0.0998)
Accuracy on the test set: 96.12 %
Saved digits_cnn.onnx (228 KB)
```

Output of `./18_01_cnn_digits`:

```
2500 digits classified in 36 ms
Accuracy on the test set: 96.12 % (2403 of 2500)

Confusion matrix (rows = truth, columns = predicted):

         0    1    2    3    4    5    6    7    8    9  | recall
  0 |  247    0    1    0    0    0    2    0    0    0  | 98.8 %
  1 |    0  244    2    0    0    0    0    3    1    0  | 97.6 %
  2 |    0    0  237    6    1    0    0    1    5    0  | 94.8 %
  3 |    0    0    3  238    0    4    0    2    2    1  | 95.2 %
  4 |    1    0    0    0  238    0    2    1    0    8  | 95.2 %
  5 |    1    0    1    1    0  243    0    1    1    2  | 97.2 %
  6 |    1    1    0    0    0    3  245    0    0    0  | 98.0 %
  7 |    0    0    5    0    0    0    0  235    2    8  | 94.0 %
  8 |    0    1    3    1    1    0    0    0  236    8  | 94.4 %
  9 |    2    1    0    0    1    1    0    3    2  240  | 96.0 %

Most confused pair: 7 and 9, 11 errors (7 taken for 9: 8, 9 taken for 7: 3)
```

- **The network gets 96.1 % right; in 17_04, k-NN gets 91.8 % and the SVM 90.4 %**, on the same 2500 digits. And that is even though the network has seen fewer samples: 2000, because 500 are set aside for validation. The advantage comes from the convolutions, which look for the same stroke anywhere, while for k-NN and the SVM every pixel is a separate feature.
- **The same network gives the same accuracy in PyTorch and in OpenCV**: 96.12 % in both. The ONNX file holds the architecture and the weights, and `cv::dnn` only has to go through them.
- **Validation decides and the test set only measures.** The epoch kept is the one with the lowest validation loss, number 20, not the last one. If the choice were made with the test set, its accuracy would no longer say how the network will do on new digits.
- **Without regularization, overfitting shows.** With `--no-regularization`, the training loss drops to 0.002, almost zero, and the validation loss stops going down: it reaches 0.129 at epoch 15 and ends at 0.143. The network is learning the samples by heart. The accuracy on the test set drops to 94.2 %.
- **With regularization, the training loss stays above the validation loss.** It is not a mistake: the first one is measured with dropout on and the digits shifted, and the second one, with none of that.
- **Look at the failures.** Many of them would make a person hesitate too, like the closed fours that look like nines.

### How it works

**The network** is two blocks of 3 × 3 convolution, ReLU and max pooling, with 16 and 32 filters, and two dense layers. A 20 × 20 digit becomes 16 maps of 10 × 10, then 32 of 5 × 5 and, once flattened, 800 values that go into the layer of 64. Of the 56 714 parameters, 51 264 are in that layer and only 4800 in the convolutions. The output is 10 scores, one per digit.

**Training** repeats, for each batch of 32 digits, the usual four steps:

```python
loss = nn.functional.cross_entropy(model(inputs), labels[batch])   # forward pass and loss
optimizer.zero_grad()    # the gradients add up unless they are cleared
loss.backward()          # backpropagation
optimizer.step()         # Adam moves the weights
```

- `cross_entropy` takes the raw scores and applies the softmax inside. That is why the network does not have it as its last layer.
- `model.train()` and `model.eval()` turn dropout on and off. Forgetting the second one when validating or exporting leaves the network switching neurons off at random.
- `shift` moves each digit by one pixel at most in each direction, differently in every epoch: this is the data augmentation.
- Training uses a single thread. With several, the order of the sums changes the last decimals and, after 30 epochs, the result is another network even with the same seed.

**The export** uses `torch.onnx.export` with `dynamo=False`, as in [18_04](#18_04), because OpenCV cannot read the graph of the new exporter. `dynamic_axes` leaves the batch size free: without it, the network would only take one digit at a time.

**In C++**, the digits are classified one hundred at a time. The images are packed into a [100, 1, 20, 20] tensor:

```cpp
cv::Mat cv::dnn::blobFromImages(cv::InputArrayOfArrays images, double scalefactor = 1.0,
                                cv::Size size = cv::Size(),
                                const cv::Scalar & mean = cv::Scalar(),
                                bool swapRB = false, bool crop = false, int ddepth = CV_32F);
```

- `images`: a vector of images of the same size and number of channels.
- `scalefactor`: 1/255, the same scale as in training. The other parameters are those of `cv::dnn::blobFromImage`, explained in [18_02](#18_02).

`net.forward()` returns a 100 × 10 matrix, with one row per digit, and the column with the highest score is the answer. The softmax is computed separately, only to sort the failures by the probability the network gave them.

### Things to try

1. Train with `--seed=1` and `--seed=2`. How much does the accuracy on the test set change? From what difference between two networks would you start to take it seriously?
2. Train with `--epochs=100`, with and without `--no-regularization`. Which epoch does each one keep, and what do the two losses do from there on?
3. Remove the two convolutions and leave only the dense layers. How many parameters does the network have now, and how accurate is it?
4. In `main.cpp`, change `1.0 / 255.0` into `1.0`. Does it give any error? What accuracy comes out? Make the same change in [18_02](#18_02): which of the two networks tolerates it?

<a id="18_02"></a>
## 18_02 · Detection with YOLOv4-tiny

Code: [`18_02_yolov4_darknet`](../../18_deep_learning/18_02_yolov4_darknet/main.cpp)

Loads YOLOv4-tiny in its original Darknet format (a `.cfg` with the architecture and a `.weights` with the weights) and runs it frame by frame on a video. Every frame goes through the same pipeline: prepare the input, run the network, keep the predictions above the confidence threshold, suppress the repeated boxes and draw the ones left.

### Build and run

```bash
cmake --build vision_examples/build --target 18_02_yolov4_darknet   # or: make, in the example's folder
cd vision_examples/bin
./18_02_yolov4_darknet                          # pedestrians.avi
./18_02_yolov4_darknet my_video.mp4             # any video
./18_02_yolov4_darknet ../../data/fruits.jpg    # an image (see below)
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

- **The console only confirms that the model loaded.** Everything else is in the window. The time drawn there is that of the network, without the preparation or the post-processing, and on a desktop CPU it is in the order of a few tens of milliseconds per frame. With a single image it is longer, because it is that of the first pass, which also prepares the network.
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

1. Lower `CONF_THRESHOLD` to 0.25, the one of [18_03](#18_03), and raise it to 0.7. Which detections appear or disappear?
2. Set `NMS_THRESHOLD` to 0.1 and to 0.9. In which case do you see duplicated boxes on the same person, and in which is one of two crossing people lost?
3. Change the input to 320 × 320 and to 608 × 608 (multiples of 32). How do the time and the detections of the small people in the background change?
4. Run it on `../../data/fruits.jpg`. What does it detect, and which fruits can it not name because they are not in `coco.names`?

<a id="18_03"></a>
## 18_03 · Detection with YOLO11

Code: [`18_03_yolo_ultralytics`](../../18_deep_learning/18_03_yolo_ultralytics/main.cpp)

Does the same as [18_02](#18_02) with a model of another generation: YOLO11n, by Ultralytics, exported to ONNX and loaded with `cv::dnn::readNetFromONNX`. OpenCV only runs the network: training and export happen elsewhere, with the tools of whoever makes the model. What changes from 18_02 is the shape of the output.

### Build and run

```bash
pip install --user --break-system-packages ultralytics onnx onnxruntime onnxslim   # once
cmake --build vision_examples/build --target 18_03_yolo_ultralytics   # or: make, in the example's folder
cd vision_examples/bin
./18_03_yolo_ultralytics                          # pedestrians.avi
./18_03_yolo_ultralytics my_video.mp4             # any video
```

The model is not downloaded ready-made: the first build runs `export_model.py`, which downloads the YOLO11n weights (`yolo11n.pt`) from Ultralytics, exports them to `data/models/yolo11/yolo11n.onnx`, writes `coco.names` and deletes the `.pt`. It needs network access and the four Python packages of the first line. Without them, the build warns and skips the export. The `ultralytics` package and the YOLO11 weights are under **AGPL-3.0**, not MIT like this repository: whoever ships them in a product or service must comply with that license or get Ultralytics' commercial one.

**It needs OpenCV 4.9 or later.** Older versions cannot read the `Split` node of YOLO11's attention block, and `readNetFromONNX` fails.

With an OpenCV that supports it, the window *YOLO11 (Ultralytics)* opens, with the boxes and the network time preceded by `YOLO11n:`. The keys and the behavior with single images are those of [18_02](#18_02).

### What to look at

With OpenCV 4.6, the program never gets to open the window:

```
[ERROR:0@0.046] global ./modules/dnn/src/onnx/onnx_importer.cpp (1018) handleNode DNN/ONNX: ERROR during processing node with 2 inputs and 3 outputs: [Split]:(onnx_node!/model.10/m/m.0/attn/Split) from domain='ai.onnx'
Error: cannot load ../../data/models/yolo11/yolo11n.onnx
The file is there, so this is almost certainly the OpenCV version: YOLO11 needs >= 4.9 and you have 4.6.0
```

With OpenCV 4.9 or later, the console shows a header like that of 18_02 with one more line, `Model: yolo11n.onnx (nano)`, and the rest is in the window.

- **The error tells the two possible causes apart.** `readNetFromONNX` does not return an empty network but throws an exception, and the example checks whether the file exists: if it does, the problem is the OpenCV version, and if not, the model still has to be exported.
- **The thresholds are more permissive than those of 18_02**: confidence 0.25 and suppression at IoU 0.45, against 0.5 and 0.4. Look at the low-confidence boxes that survive and at whether they are real objects.
- **Compare the time per frame with that of 18_02.** YOLO11n has fewer parameters than YOLOv4-tiny, but that alone does not say which of the two is faster (the book leaves it as an exercise).

### How it works

Loading goes inside a `try`, because `readNetFromONNX` throws an exception if it cannot read the model:

```cpp
cv::dnn::Net cv::dnn::readNetFromONNX(const cv::String & onnxFile);
```

- `onnxFile`: the path of the `.onnx`, which holds the architecture and the weights in a single file.
- It returns the network, ready for `setInput` and `forward`.

The input is prepared with `cv::dnn::blobFromImage` as in [18_02](#18_02), with `1/255`, `swapRB` and no mean, but at 640 × 640. The image is stretched to that size without keeping its aspect ratio, so width and height need different scale factors (`x_scale`, `y_scale`) to take the boxes back to the original image. Ultralytics, in Python, pads the image with bands to keep the aspect ratio (letterboxing), and that is why its confidences can differ slightly from those of this example.

The output is a single tensor of [1, 84, 8400]: 8400 predictions, one per cell of the three grids, and for each one four box values and the 80 class scores, with no objectness. `postprocess` reorganizes it as [84, 8400] with `reshape` and transposes it to [8400, 84] so that each row is one prediction. From there on everything is as in 18_02: the best class of each row with `cv::minMaxLoc`, the confidence threshold, the conversion to pixels (the boxes already come in pixels of the 640 × 640 input, not normalized) and `cv::dnn::NMSBoxes`.

### Things to try

1. Run 18_02 and 18_03 on the same video. Which one takes longer per frame on your machine, and do they detect the same objects?
2. Raise `CONF_THRESHOLD` to 0.5, the one of 18_02. Which boxes disappear?
3. Replace the stretching with letterboxing: resize keeping the aspect ratio, pad up to 640 × 640 and correct the boxes. Do the confidences change?
4. Export `yolo11s.pt` instead of `yolo11n.pt` (in `export_model.py`, and the path in `main.cpp`). How much longer does it take, and what does it detect that it did not before?
5. Blur each frame with `cv::GaussianBlur` (σ = 5) before the network, and then, instead, darken it ten times (`convertTo` with `alpha = 0.1`). Count the boxes left after the NMS: which of the two changes loses more people?

<a id="18_04"></a>
## 18_04 · Semantic segmentation

Code: [`18_04_semantic_segmentation`](../../18_deep_learning/18_04_semantic_segmentation/main.cpp)

Runs DeepLabV3 with a MobileNetV3 backbone, exported from `torchvision` to ONNX, on an image or a video. The network does not return boxes but a score per class and per pixel, and the label of each pixel is the class with the highest score. The result is colored with the PASCAL VOC palette and blended with the photo.

### Build and run

```bash
pip install --user --break-system-packages torch torchvision onnxscript   # once
cmake --build vision_examples/build --target 18_04_semantic_segmentation   # or: make, in the example's folder
cd vision_examples/bin
./18_04_semantic_segmentation                          # football_player.png
./18_04_semantic_segmentation ../../data/pedestrians.avi     # a video, frame by frame
./18_04_semantic_segmentation my_photo.jpg             # any image
```

As in [18_03](#18_03), the model is exported locally: the first build runs `export_model.py`, which downloads the DeepLabV3-MobileNetV3 weights from `torchvision`, exports them to `data/models/deeplabv3/deeplabv3_mobilenetv3.onnx` with a fixed 384 × 384 input and writes `voc.names`. It needs network access and the packages of the first line. The export has been tested with torch 2.3.1 and 2.14. Since torch 2.5, `torch.onnx.export` accepts a `dynamo` argument, and since 2.9 the dynamo exporter is the default; whenever the argument exists the script asks for the legacy exporter, because the dynamo one produces a graph that OpenCV's ONNX importer cannot read.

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

`makeBlob` prepares the input with `cv::dnn::blobFromImage` (signature in [18_02](#18_02)):

```cpp
cv::Mat blob = cv::dnn::blobFromImage(frame, 1.0 / 255.0, cv::Size(384, 384),
                                      MEAN * 255.0, true, false);
for (int c = 0; c < 3; ++c) {          // the division by the standard deviation
  cv::Mat plane(384, 384, CV_32F, blob.ptr<float>(0, c));
  plane /= STD[c];
}
```

- `blobFromImage` computes `scalefactor · (pixel − mean)`, which covers the `1/255` and the subtraction of the ImageNet mean (multiplied by 255 because it is subtracted before scaling), but it has no per-channel standard deviation.
- The `torchvision` models were trained with the ImageNet normalization, so that division is done by hand on the three planes of the tensor, which in the NCHW layout are three consecutive blocks of 384 × 384 values. Forgetting it raises no error, and how much it costs depends on the photo: with `football_player.png` the mask hardly changes, and with `fruits.jpg` almost the whole image becomes `diningtable`.

`net.forward()` returns a 1 × 21 × 384 × 384 volume, one score per class and per pixel. `argmaxPerPixel` turns it into a label image without visiting the pixels one by one: it starts from channel 0 as the best score and, for each of the other 20, marks with `cv::compare` where it beats it, copies its score there and writes its class number. That is 21 passes over the image.

The label map is taken back to the size of the image with `cv::resize` and `cv::INTER_NEAREST` interpolation, the only acceptable one for labels: interpolating linearly between class 7 and class 15 would invent class 11, which has nothing to do with either. Then each label is replaced by its color in the PASCAL VOC palette, which `vocPalette` generates the way the dataset defines it, interleaving the bits of the class number, and `cv::addWeighted` blends the mask (weight 0.55) with the photo.

### Things to try

1. Remove the division by the standard deviation and run it on `football_player.png` and on `../../data/fruits.jpg`. In which of the two would you notice the mistake, and why does the program raise no error?
2. Run it on `pedestrians.avi`. How long does the first frame take compared with the next ones?
3. Replace `cv::INTER_NEAREST` with `cv::INTER_LINEAR` when resizing the labels. Which classes appear on the borders of the people?
4. Count the connected components of the `person` mask with `cv::connectedComponents`. How many come out on `football_player.png`, and would that be enough to count people?

<a id="18_05"></a>
## 18_05 · Segmentation with one click

Code: [`18_05_promptable_segmentation`](../../18_deep_learning/18_05_promptable_segmentation/main.py)

Segments whatever is under a click with MobileSAM, a light version of SAM. The model has no list of classes: you point at something and it returns the object, whatever it is. Since a click is ambiguous (on a football player it can mean the shirt, the kit or the person), it answers with **three masks**, from the part to the whole, each with a score.

**It is the only example of the repository written in Python**, and the reason is OpenCV. SAM has two parts: an encoder, which looks at the image, and a decoder, which turns the click into masks. OpenCV 4.8.1 and 4.10 load the encoder exported to ONNX, but not the decoder, because they do not support the way it uses some operations, such as `Expand` or `Slice`. OpenCV 4.6 loads neither of them. Without the decoder there are no masks, so the model runs with the `ultralytics` package, the same one that exports the network of [18_03](#18_03).

### Build and run

```bash
pip install --user --break-system-packages ultralytics   # once
cmake --build vision_examples/build --target 18_05_promptable_segmentation
cd vision_examples/bin
./18_05_promptable_segmentation                                  # the two clicks of the book
./18_05_promptable_segmentation --point 600,250                  # another point of the same photo
./18_05_promptable_segmentation my_photo.jpg --point 320,240     # another image
```

There is nothing to compile: that step downloads the weights (`mobile_sam.pt`, 40 MB) into `data/models/mobile_sam/` and leaves in `vision_examples/bin/` a link to `main.py`, so that it runs like the others. It can also be launched from the folder of the example, with `bash download_model.sh` the first time and `python3 main.py`. The weights of MobileSAM are under the Apache-2.0 license, and the `ultralytics` package, under **AGPL-3.0**.

One window opens per initial click, *Click at (1116, 1205)* and *Click at (690, 700)*, with the three masks side by side, and another one with the photo, *Click on an object (q to quit)*. Click anywhere on that photo and the result shows up in *Masks of the last click*. `q` or `Esc` end the program.

### What to look at

```
Photo of 1246x1402, encoded once in 730 ms
Click at (1116, 1205), 61 ms:
  mask 1:  0.36 % of the image, score 0.80
  mask 2:  0.84 % of the image, score 0.99
  mask 3: 11.79 % of the image, score 0.80
Click at (690, 700), 54 ms:
  mask 1:  7.43 % of the image, score 0.94
  mask 2:  8.07 % of the image, score 0.99
  mask 3: 13.42 % of the image, score 0.99
```

- **The photo is encoded once and each click costs ten times less.** Almost all the work is in the encoder, which does not depend on the click. That is what makes it possible to use the model interactively.
- **The second mask of the ball is the ball**, with a score of 0.99. The first one covers only a piece of it, and the third one adds the player, full of holes: two worse answers, and their score, 0.80, says so.
- **On the back, the three of them make sense**: the shirt and part of the shorts, the whole kit and the person. The score cannot tell which one you wanted, because that is not in the click.
- **The score is not a class probability.** The model does not know that this is a ball. It is its own estimate of how well the mask fits an object, and it is not bounded by 1: with other clicks it can go slightly above.

### How it works

`ultralytics` returns a single mask per click, and `predict` has no option to ask for more. Its predictor does, but it does not exist until the first call. So the example makes one that only serves to create it, and then wraps its `inference` method:

```python
sam = SAM(model_path)
sam.predict(image, points=[[0, 0]], labels=[1], conf=0.0, device="cpu", verbose=False)
inference = sam.predictor.inference

def three_masks(im, *positional, **named):
    return inference(im, *positional, **{**named, "multimask_output": True})

sam.predictor.inference = three_masks
```

- `points`: the clicks, in pixels of the original image.
- `labels`: 1 if the point belongs to the object and 0 if it does not. Several points can refine the selection.
- `conf`: discards the masks with a lower score. With 0, all three are kept.
- `multimask_output`: the parameter that asks for the three masks.

`predictor.set_image(image)` runs the encoder and keeps its result. From then on, `predictor(points=..., labels=...)` only runs the decoder. The masks come in `result.masks.data`, one per channel and of the size of the image, and the scores, in `result.boxes.conf`. The example sorts them by area.

The program reads its arguments before importing `ultralytics`, so `--help` works even if the package is not installed. If the package or the model is missing, it says how to get it and ends.

### Things to try

1. Click on the number of the shirt, on a boot and on the grass. In which clicks would you choose the mask with the highest score, and in which not?
2. Click on a player in the background. What do the three masks return when the object is small?
3. Change `points` and `labels` to pass two points at once, one on the back with label 1 and another on the shorts with label 0 (`points=[[[x1, y1], [x2, y2]]]`, `labels=[[1, 0]]`). Can you get only the shirt?
4. Compare the third mask of the back with the `person` one of [18_04](#18_04). Which one follows the outline better? What does each network know that the other does not?

<a id="18_06"></a>
## 18_06 · Monocular depth with MiDaS

Code: [`18_06_monocular_depth`](../../18_deep_learning/18_06_monocular_depth/main.cpp)

Runs MiDaS v2.1 small, a network trained to guess depth from one image, on the left image of the Middlebury Aloe pair, and compares its answer with the disparity measured for that pair, the same reference chapter 15 uses to grade the stereo algorithms.

### Build and run

```bash
cmake --build vision_examples/build --target 18_06_monocular_depth   # or: make, in the example's folder
cd vision_examples/bin
./18_06_monocular_depth                          # Aloe at half size, as in the book
./18_06_monocular_depth --scale=1                # full size
./18_06_monocular_depth ../../data/football_player.png --gt=         # any image, without a reference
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

The 40 ms are from an idle desktop CPU: with a busy machine, the same program gave between 101 and 127 ms. The time is measured on the second pass, because the first one includes the set-up of the network.

- **The output has no units.** It is a relative inverse depth: larger means closer, and the true disparity is `s · output + t` for some `s` and `t` the image cannot tell. One photograph of a model and one of a building can look the same.
- **The fit cheats on purpose.** `s` and `t` are fitted against the reference itself, which a real system cannot do. Even so, the error is several times that of the stereo matcher of chapter 15 (1.02 px at this size). In exchange the network answers in *every* pixel, textureless ones included.
- **The error is measured in disparity pixels, which grow with the image.** With `--scale=1` (1282 × 1110) the fit gives a mean error of 15.95 px and a median of 11.15 px, and 81.7 % of the pixels are above 3 px.
- In the error panel, look where the error concentrates: thin leaves, depth discontinuities, and the background behind the plant.

### How it works

The model is loaded with `cv::dnn::readNetFromONNX` (signature in [18_03](#18_03)) inside a `try`, because it throws an exception if the file is not there, and the example answers by explaining how to download it.

- `makeBlob` does the normalization MiDaS expects (RGB, [0, 1], ImageNet mean and standard deviation) by hand, because `blobFromImage` has no per-channel standard deviation: it converts to RGB, scales to [0, 1], resizes to 256 × 256 with bicubic interpolation, subtracts the mean and divides by the standard deviation, and only then packs it into NCHW with `blobFromImage`. It is the same preparation as [18_04](#18_04), in another order.
- `net.forward()` returns a 1 × 256 × 256 map, resized back to the image.
- The measured disparity is reduced with `cv::INTER_NEAREST`, so that no values are invented next to the unknown (0) pixels, and multiplied by the scale, because disparity grows with the size of the image.
- `fitScaleShift` solves the 2 × 2 normal equations of the least-squares line `reference ≈ s · prediction + t`, only over the pixels with a reference.

### Things to try

1. Run it on `football_player.png` or on a photo of your own with `--gt=`. Is the order of the depths (what is in front of what) right? Where does it fail?
2. Fit only `s` (no shift) and compare the error. Why does the shift matter?
3. Instead of the full reference, fit `s` and `t` with only 20 random pixels of it, as if they came from a sparse sensor (a LiDAR). How much does the error change? Bear in mind that the fit minimizes the squared error, and the program measures the absolute one.
4. Time the first `forward()` too, the one the code discards. How much longer does it take than the second, and would every frame of a video pay that cost?

---

[Guide index](README.md) · [Versión en español](../es/18_deep_learning.md)
