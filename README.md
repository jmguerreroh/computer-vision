<p align="center">
  <a href="https://jmguerreroh.github.io/computer-vision/">
    <picture>
      <source media="(prefers-color-scheme: dark)" srcset="https://jmguerreroh.github.io/computer-vision/assets/logo-header.svg">
      <img src="https://jmguerreroh.github.io/computer-vision/assets/favicon.svg" width="110" alt="Computer Vision for Robotics">
    </picture>
  </a>
</p>

<h1 align="center">Computer Vision for Robotics</h1>

<p align="center">
  The code of the book <em>Computer Vision for Robotics</em> (<em>Visión Artificial para Robótica</em>), by José Miguel Guerrero Hernández:<br>
  More than 90 examples in C++ with OpenCV, PCL and ROS 2, and a guide for each chapter.
</p>

<p align="center">
  <a href="https://jmguerreroh.github.io/computer-vision/"><strong>Website</strong></a> ·
  <a href="https://jmguerreroh.github.io/computer-vision/es/"><strong>Web en español</strong></a> ·
  <a href="https://jmguerreroh.github.io/computer-vision/installation/"><strong>Installation</strong></a> ·
  <a href="guides/README.md"><strong>Example guides</strong></a>
</p>

<p align="center">
  <a href="#requirements"><img src="https://img.shields.io/badge/Ubuntu-24.04%20%7C%2026.04-E95420?logo=ubuntu&logoColor=white" alt="Ubuntu 24.04 | 26.04"></a>
  <a href="#requirements"><img src="https://img.shields.io/badge/OpenCV-4.6%20%7C%204.10-5C3EE8?logo=opencv&logoColor=white" alt="OpenCV 4.6 | 4.10"></a>
  <a href="#requirements"><img src="https://img.shields.io/badge/PCL-1.14%20%7C%201.15-2B6CB0" alt="PCL 1.14 | 1.15"></a>
  <a href="#ros-2"><img src="https://img.shields.io/badge/ROS%202-Jazzy%20%7C%20Lyrical-22314E?logo=ros&logoColor=white" alt="ROS 2 Jazzy | Lyrical"></a>
  <img src="https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white" alt="C++17">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-yellow" alt="License: MIT"></a>
</p>

<p align="center">
  <a href="https://jmguerreroh.github.io/computer-vision/"><img src="https://img.shields.io/github/actions/workflow/status/jmguerreroh/computer-vision/site.yml?branch=master&label=docs&logo=materialformkdocs&logoColor=white" alt="docs"></a>
  <a href="https://github.com/jmguerreroh/computer-vision/actions/workflows/examples.yml"><img src="https://img.shields.io/github/actions/workflow/status/jmguerreroh/computer-vision/examples.yml?branch=master&label=examples&logo=opencv&logoColor=white" alt="examples"></a>
  <a href="https://github.com/jmguerreroh/computer-vision/actions/workflows/ros-jazzy.yml"><img src="https://img.shields.io/github/actions/workflow/status/jmguerreroh/computer-vision/ros-jazzy.yml?branch=master&label=ROS%202%20Jazzy&logo=ros&logoColor=white" alt="ROS 2 Jazzy"></a>
  <a href="https://github.com/jmguerreroh/computer-vision/actions/workflows/ros-lyrical.yml"><img src="https://img.shields.io/github/actions/workflow/status/jmguerreroh/computer-vision/ros-lyrical.yml?branch=master&label=ROS%202%20Lyrical&logo=ros&logoColor=white" alt="ROS 2 Lyrical"></a>
  <a href="https://github.com/jmguerreroh/computer-vision/actions/workflows/repo.yml"><img src="https://img.shields.io/github/actions/workflow/status/jmguerreroh/computer-vision/repo.yml?branch=master&label=repo&logo=githubactions&logoColor=white" alt="repo"></a>
  <a href="https://github.com/jmguerreroh/computer-vision/actions/workflows/weekly.yml"><img src="https://img.shields.io/github/actions/workflow/status/jmguerreroh/computer-vision/weekly.yml?branch=master&label=weekly&logo=githubactions&logoColor=white" alt="weekly"></a>
</p>

<table align="center">
  <tr>
    <td align="center"><a href="https://jmguerreroh.github.io/computer-vision/08_edge_detection/#08_04"><img src=".github/images/contours.webp" width="200" alt="Contours of several coins"></a><br><sub>Contours</sub></td>
    <td align="center"><a href="https://jmguerreroh.github.io/computer-vision/10_region_segmentation/#10_02"><img src=".github/images/components.webp" width="200" alt="Coins, each one in its own color"></a><br><sub>Connected components</sub></td>
    <td align="center"><a href="https://jmguerreroh.github.io/computer-vision/13_keypoints/#13_04"><img src=".github/images/orb.webp" width="200" alt="ORB features on a building"></a><br><sub>ORB features</sub></td>
    <td align="center"><a href="https://jmguerreroh.github.io/computer-vision/19_vision_ros2/#slam_demo"><img src=".github/images/slam.webp" width="200" alt="3D map of a building with three floors"></a><br><sub>3D mapping</sub></td>
  </tr>
</table>

The [website](https://jmguerreroh.github.io/computer-vision/) shows what every example does without installing anything: the images it produces, its point clouds in 3D and, in 49 of them, a demo to change the parameters in the browser. This repository is also the lab material of the Computer Vision subject of the Robotics Software Engineering Degree at [Universidad Rey Juan Carlos].

## Quick start

On Ubuntu 24.04 or 26.04, with the packages of the distribution:

```bash
sudo apt update
sudo apt install build-essential cmake git pkg-config libopencv-dev libpcl-dev
git clone https://github.com/jmguerreroh/computer-vision.git && cd computer-vision
echo "export OPENCV_SAMPLES_DATA_PATH=$(pwd)/data/" >> ~/.bashrc && source ~/.bashrc
cmake -B vision_examples/build && cmake --build vision_examples/build -j4
cd vision_examples/bin && ./03_01_read_image
```

The **[installation guide](guides/en/installation.md)** ([en español](guides/es/installation.md)) explains each step, how to build the libraries from source, the most common problems, and the optional models of chapter 18.

## Requirements

| | Ubuntu 24.04 | Ubuntu 26.04 | Needed for |
|---|---|---|---|
| OpenCV | 4.6.0 | 4.10.0 | everything |
| PCL | 1.14.0 | 1.15.1 | eight examples of chapter 15 (optional) |
| ROS 2 | Jazzy | Lyrical | chapter 19 (optional) |

These are the versions tested, with a C++17 compiler. The book and the guides give the results of Ubuntu 24.04. Only `18_03_yolo_ultralytics` needs a newer OpenCV than the one there: 4.9 or later.

## Contents

One folder per chapter of the book, and one folder per example inside it. Chapter 1 is the introduction and has no code.

| Chapter | Guide | What its examples cover | Examples |
|---|---|---|---|
| 2 | [Image formation](https://jmguerreroh.github.io/computer-vision/02_image_formation/) | thin lens and depth of field | [1](02_image_formation/) |
| 3 | [The digital image and color](https://jmguerreroh.github.io/computer-vision/03_digital_image_and_color/) | reading images, color spaces, regions of interest, pixel access, video | [5](03_digital_image_and_color/) |
| 4 | [Pixel operations and spatial filtering](https://jmguerreroh.github.io/computer-vision/04_pixel_and_filtering/) | point and bitwise operations, convolution, gamma, smoothing, repairing the defects of a sensor | [6](04_pixel_and_filtering/) |
| 5 | [The histogram](https://jmguerreroh.github.io/computer-vision/05_histogram/) | equalization, comparison, matching | [3](05_histogram/) |
| 6 | [Frequency-domain transforms](https://jmguerreroh.github.io/computer-vision/06_frequency/) | DFT and frequency filtering, DCT, wavelets, Gabor filters, homomorphic filter | [5](06_frequency/) |
| 7 | [Geometric transforms and registration](https://jmguerreroh.github.io/computer-vision/07_geometric_and_registration/) | interpolation, affine transforms, perspective correction | [3](07_geometric_and_registration/) |
| 8 | [Edge detection](https://jmguerreroh.github.io/computer-vision/08_edge_detection/) | Sobel, Canny, Laplacian and zero crossings, points and lines, contours, chain code | [5](08_edge_detection/) |
| 9 | [Model fitting](https://jmguerreroh.github.io/computer-vision/09_model_fitting/) | Hough lines and circles, RANSAC, active contours | [4](09_model_fitting/) |
| 10 | [Region segmentation](https://jmguerreroh.github.io/computer-vision/10_region_segmentation/) | thresholds, connected components, region growing, split and merge, color | [5](10_region_segmentation/) |
| 11 | [Morphological operations](https://jmguerreroh.github.io/computer-vision/11_morphological_operations/) | erode/dilate, gradient, hit-or-miss, skeletonization, opening/closing, top-hat illumination, distance + watershed | [7](11_morphological_operations/) |
| 12 | [Region descriptors](https://jmguerreroh.github.io/computer-vision/12_region_descriptors/) | convex hull, shape properties, texture (GLCM and LBP), region moments, Hu moments | [5](12_region_descriptors/) |
| 13 | [Keypoints](https://jmguerreroh.github.io/computer-vision/13_keypoints/) | Harris, Shi-Tomasi, SIFT, ORB, RANSAC matching | [5](13_keypoints/) |
| 14 | [Camera geometry and calibration](https://jmguerreroh.github.io/computer-vision/14_camera_calibration/) | chessboard calibration, pose estimation (PnP), stereo calibration + rectification | [3](14_camera_calibration/) |
| 15 | [3D vision and point clouds](https://jmguerreroh.github.io/computer-vision/15_3d_and_point_clouds/) | epipolar geometry, disparity, disparity to point cloud, two-view reconstruction, RGB-D visual odometry (TUM), OpenCV ICP, PCL I/O, visualizers, PCL ICP, RANSAC model fitting, registration, plane + clustering, correspondence | [14](15_3d_and_point_clouds/) |
| 16 | [Optical flow and tracking](https://jmguerreroh.github.io/computer-vision/16_optical_flow_and_tracking/) | frame difference, Lucas-Kanade, Farnebäck and Horn-Schunck dense flow, background subtraction, Kalman tracking, object tracking, EKF sensor fusion | [7](16_optical_flow_and_tracking/) |
| 17 | [Classical machine learning](https://jmguerreroh.github.io/computer-vision/17_classical_ml/) | k-NN, SVM, classifier comparison, k-means, self-organizing map | [6](17_classical_ml/) |
| 18 | [Deep learning](https://jmguerreroh.github.io/computer-vision/18_deep_learning/) | training a small CNN, YOLOv4, YOLO11, semantic segmentation, segmentation from a click (MobileSAM), monocular depth | [6](18_deep_learning/) |
| 19 | [Vision in ROS 2](https://jmguerreroh.github.io/computer-vision/19_vision_ros2/) | images, transports, synchronization, point clouds, SLAM | [6](19_vision_ros2/) |

Every example runs on its own, in any order, and has a section in the guide of its chapter: how to run it, the output to expect, how it works and what to try next. The guides are in [English](guides/en/README.md) and [Spanish](guides/es/README.md), like the [notation of the book](guides/en/notation.md).

## Running an example

```bash
cd vision_examples/bin
./08_02_canny_edges                 # with its default image, the one in the book
./08_02_canny_edges my_photo.jpg    # with yours
./08_02_canny_edges --help          # what it accepts and its default values
```

To build only one, use its own folder: `make` for the OpenCV examples, `cmake` for the PCL ones ([details](guides/en/installation.md#build)).

`18_05` is written in Python and needs no build: run `python3 main.py` in its folder.

## ROS 2

The packages of chapter 19 are built separately, from the root of the repository:

```bash
rosdep install --from-paths 19_vision_ros2 --ignore-src -r -y
colcon build --base-paths 19_vision_ros2 --symlink-install
source install/setup.bash
```

See the [installation guide](guides/en/installation.md#ros2) and the [guide of the chapter](guides/en/19_vision_ros2.md), which also prepares StrataSLAM for `slam_demo`.

## Repository layout

| Folder | What it holds |
|---|---|
| `02_image_formation` … `19_vision_ros2` | the examples, by chapter |
| [`guides/`](guides/README.md) | the example guides, in English and Spanish; the website is generated from them |
| [`data/`](data/README.md) | the images, videos and point clouds of the examples, with their licenses |
| [`tools/`](tools/ci/README.md) | the automatic checks and the website generator |

Every change is built and tested on both Ubuntu releases, and once a week all the examples are run in full. [`tools/ci`](tools/ci/README.md) explains the checks and how to run them locally, and [`CONTRIBUTING.md`](CONTRIBUTING.md) how to change a guide and its translation.

## Citing

If you use these examples, please cite the book. The *Cite this repository* button of GitHub gives the reference, from [CITATION.cff](CITATION.cff).

```bibtex
@book{guerrero_computer_vision,
  author = {Guerrero Hern{\'a}ndez, Jos{\'e} Miguel},
  title  = {Computer Vision for Robotics}
}
```

## Author and license

Made by [José Miguel Guerrero Hernández], Associate Professor at [Universidad Rey Juan Carlos].

The code is under the [MIT license](LICENSE). The files in `data/` keep the license of their source, listed in [data/README.md](data/README.md), and so do the models of chapter 18: AGPL-3.0 for the Ultralytics YOLO11 of `18_03` and for the `ultralytics` package, which also runs `18_05`.

[Universidad Rey Juan Carlos]: https://www.urjc.es/
[José Miguel Guerrero Hernández]: https://sites.google.com/view/jmguerrero
