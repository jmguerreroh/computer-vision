# Installation

[Versión en español](../es/installation.md) · [Index](README.md)

How to install the libraries, build the examples and run them on Ubuntu, from a fresh system. Commands are written from the root of the repository unless they say otherwise.

<a id="quick"></a>
## Quick start

For Ubuntu 24.04 or 26.04, with the packages of the distribution:

```bash
sudo apt update
sudo apt install build-essential cmake git pkg-config libopencv-dev libpcl-dev
git clone https://github.com/jmguerreroh/computer-vision.git && cd computer-vision
echo "export OPENCV_SAMPLES_DATA_PATH=$(pwd)/data/" >> ~/.bashrc && source ~/.bashrc
cmake -B vision_examples/build && cmake --build vision_examples/build -j4
cd vision_examples/bin && ./03_01_read_image
```

If a window opens with *The Starry Night*, everything works: go on with the [guide of chapter 2](02_image_formation.md). The rest of this page explains each step and the optional parts.

<a id="requirements"></a>
## Requirements

| | Ubuntu 24.04 | Ubuntu 26.04 | Needed for |
|---|---|---|---|
| C++ compiler | C++17 | C++17 | everything |
| OpenCV | 4.6.0 | 4.10.0 | everything |
| PCL | 1.14.0 | 1.15.1 | eight examples of chapter 15 |
| ROS 2 | Jazzy | Lyrical | chapter 19 |

- **The reference is Ubuntu 24.04**: the book and the guides give the results obtained there. All the examples also build on 26.04.
- **PCL is optional.** If PCL 1.10 or later is not found, the build warns and skips its eight examples; the rest build without it.
- **`18_03` needs OpenCV 4.9 or later**, so with distribution packages it only runs on 26.04. On an older version it says so and exits; `18_02` covers the same ground with a model that loads anywhere.
- **Some examples use `opencv_contrib`** (`ximgproc`, `aruco`, `surface_matching`, `viz`, `tracking`): `11_04`, `14_02`, `15_02`, `15_06` and `16_06`. The Ubuntu package includes it; when building OpenCV yourself, it has to be [added](#from-source).

<a id="other-systems"></a>
### On Windows or macOS

The examples are built and tested only on Ubuntu. On another system, the simplest way is to run Ubuntu inside it and follow this page from there:

- **Windows**: [WSL 2](https://learn.microsoft.com/windows/wsl/install) with Ubuntu 24.04, installed from PowerShell with `wsl --install -d Ubuntu-24.04`. On Windows 11, and on an up-to-date Windows 10, the windows of the examples should open on the desktop with nothing else to install. The webcam, on the other hand, is not visible from WSL 2 by default: give the examples that use it a video file when they accept one.
- **macOS**: a virtual machine with Ubuntu 24.04 desktop. On a Mac with an Apple processor it has to be the ARM 64-bit version of Ubuntu.

If a PCL window fails there, look at [Common problems](#problems).

<a id="packages"></a>
## Install the libraries

```bash
sudo apt update
sudo apt install build-essential cmake git pkg-config   # build tools
sudo apt install libopencv-dev                          # OpenCV, with contrib
sudo apt install libpcl-dev                             # PCL
```

With everything they depend on, they take up 3.4 GB on Ubuntu 24.04 and 4.8 GB on 26.04.

To see which versions were installed:

```bash
pkg-config --modversion opencv4
dpkg -s libpcl-dev | grep Version
```

<a id="data"></a>
## Get the code and set the data path

```bash
git clone https://github.com/jmguerreroh/computer-vision.git
cd computer-vision
echo "export OPENCV_SAMPLES_DATA_PATH=$(pwd)/data/" >> ~/.bashrc
source ~/.bashrc
```

The examples find their default images without the variable. It saves typing when you choose another one: with it, `./08_02_canny_edges coins.png` finds the image in `data/` by its name alone. If you move the repository, change it in `~/.bashrc`.

<a id="build"></a>
## Build

**All the examples at once**, which is the recommended way:

```bash
cmake -B vision_examples/build
cmake --build vision_examples/build -j4   # four files at a time
```

With `-j4` it takes about one minute on a recent computer, instead of three, plus what the models of chapter 18 take to download the first time. Raise the number if you have cores and memory to spare, and lower it if the computer runs out of memory: the PCL examples need the most.

The executables are left in `vision_examples/bin/`, each named after its folder. To build only one, add `--target`:

```bash
cmake --build vision_examples/build --target 08_02_canny_edges
```

**A single example, in its own folder.** The OpenCV ones have a `Makefile`:

```bash
cd 08_edge_detection/08_02_canny_edges
make
./08_02_canny_edges
```

and the PCL ones, a `CMakeLists.txt`:

```bash
cd 15_3d_and_point_clouds/15_10_pcl_icp
cmake -B build && cmake --build build
./build/15_10_pcl_icp
```

`18_05` is written in Python and is not built: it runs with `python3 main.py` in its folder.

<a id="run"></a>
## Run

```bash
cd vision_examples/bin
./08_02_canny_edges                 # with its default image
./08_02_canny_edges my_photo.jpg    # with yours
./08_02_canny_edges --help          # what it accepts and its default values
```

- **Launch them from `vision_examples/bin/` or from the folder of the example.** The default inputs are written as `../../data/...`, a path that does not exist from the root of the repository.
- **Almost all of them run without arguments.** `15_09` is a menu and needs an option, for instance `-s`. `03_05` opens the camera; without one, give it a file, such as `../../data/pedestrians.avi`.
- **The images are those of the book.** They are processed at full resolution and only reduced to be shown. The exception is `16_03`, which halves the frames before computing the flow (`--scale=1.0` avoids it).
- **Some examples write files** in the current folder: `03_05` always saves `output.avi`, `15_03` a `cloud.ply` of about 40 MB, and `15_04` a small `two_view_cloud.ply`. `15_12` writes one `result_*.pcd` per pair of clouds. In `14_01`, `14_03`, `15_03`, `15_04` and `17_02` the destination is set with `--out`, and in `15_02` with `--dst_path`.

<a id="models"></a>
## Optional: models of chapter 18 and data of `15_05`

The build tries to obtain the models of chapter 18 by itself. If it cannot, it warns and goes on, and the example says what is missing when it is run.

| Example | What it needs | How it is obtained |
|---|---|---|
| `18_02` | YOLOv4-tiny, 24 MB | downloaded; needs `wget` or `curl` |
| `18_06` | MiDaS v2.1 small, 66 MB | downloaded; needs `wget` or `curl` |
| `18_03` | YOLO11 in ONNX | exported with Python |
| `18_04` | DeepLabV3 in ONNX | exported with Python |
| `18_05` | MobileSAM, 40 MB, and the `ultralytics` package | downloaded; needs `wget` or `curl`, and the package is installed with `pip` |
| `15_05` | TUM RGB-D sequence, 350 MB | `bash download_data.sh` in its folder |

`18_01` is not in the table because its network comes with the repository, in `data/digits_cnn.onnx`. PyTorch is only needed to train it again with `train.py`.

For the ones that use Python:

```bash
sudo apt install python3-pip
pip install --user --break-system-packages torch torchvision --index-url https://download.pytorch.org/whl/cpu
pip install --user --break-system-packages ultralytics onnx onnxruntime onnxslim onnxscript
```

PyTorch is used by `18_03`, `18_04`, `18_05` and the training of `18_01`. The first line installs the version for the CPU, which is enough for everything here: the two lines take up 1.5 GB. Without `--index-url`, `pip` installs the one for NVIDIA cards, which takes up several GB more. Keep the order: `ultralytics` would bring that one by itself if PyTorch were not there yet.

Then build again, or run `bash download_model.sh` in the folder of the example. The `ultralytics` package and its YOLO11 weights are under the AGPL-3.0 license, not MIT: bear it in mind before including them in a product. The MobileSAM weights are Apache-2.0, but `18_05` runs them with that same package.

<a id="ros2"></a>
## ROS 2: chapter 19

The packages of `19_vision_ros2` are built separately, with `colcon`, and need [ROS 2 Jazzy](https://docs.ros.org/en/jazzy/Installation.html) (Ubuntu 24.04) or [Lyrical](https://docs.ros.org/en/lyrical/Installation.html) (Ubuntu 26.04). The workspace is the root of the repository itself:

```bash
source /opt/ros/jazzy/setup.bash       # or /opt/ros/lyrical/setup.bash
sudo rosdep init && rosdep update      # only once per machine, if never done
rosdep install --from-paths 19_vision_ros2 --ignore-src -r -y
colcon build --base-paths 19_vision_ros2 --symlink-install
source install/setup.bash
```

- **`colcon build` has to be launched from the root.** From another folder it finds no package and ends without an error, with `Summary: 0 packages finished`.
- **`rosdep` warns that it does not know `strataslam_ros`.** This is expected: only `slam_demo` needs StrataSLAM, and it is prepared separately with `19_vision_ros2/slam_demo/get_strataslam.sh`.

The [guide of chapter 19](19_vision_ros2.md) goes on from here, package by package.

<a id="from-source"></a>
## Build OpenCV or PCL from source

Only needed for a version other than the one in Ubuntu, or for CUDA.

### OpenCV

The dependencies first:

```bash
sudo apt install build-essential cmake git pkg-config libgtk-3-dev \
    libavcodec-dev libavformat-dev libswscale-dev libv4l-dev \
    libxvidcore-dev libx264-dev libjpeg-dev libpng-dev libtiff-dev \
    gfortran openexr libopenblas-dev python3-dev python3-numpy \
    libtbb-dev libdc1394-dev
```

Then OpenCV and `opencv_contrib`, both at the same 4.x version. Do not use the default branch, which may already be OpenCV 5:

```bash
mkdir ~/opencv_build && cd ~/opencv_build
git clone --depth 1 -b 4.10.0 https://github.com/opencv/opencv.git
git clone --depth 1 -b 4.10.0 https://github.com/opencv/opencv_contrib.git
cd opencv && mkdir build && cd build
cmake -D CMAKE_BUILD_TYPE=RELEASE \
    -D CMAKE_INSTALL_PREFIX=/usr/local \
    -D OPENCV_GENERATE_PKGCONFIG=ON \
    -D OPENCV_EXTRA_MODULES_PATH=~/opencv_build/opencv_contrib/modules \
    ..
make -j$(nproc)
sudo make install
sudo ldconfig
```

For CUDA, add these options to `cmake`, with the [compute capability of your GPU](https://developer.nvidia.com/cuda-gpus) in `CUDA_ARCH_BIN`:

```bash
    -D WITH_CUDA=ON -D OPENCV_DNN_CUDA=ON -D WITH_CUDNN=ON -D WITH_CUBLAS=1 \
    -D ENABLE_FAST_MATH=1 -D CUDA_FAST_MATH=1 -D CUDA_ARCH_BIN=8.6 \
```

### PCL

```bash
mkdir ~/pcl_build && cd ~/pcl_build
git clone --recursive https://github.com/PointCloudLibrary/pcl.git
cd pcl && mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j$(nproc)
sudo make install
sudo ldconfig
```

The [official PCL guide](https://pcl.readthedocs.io/projects/tutorials/en/latest/compiling_pcl_posix.html) has the details.

<a id="problems"></a>
## Common problems

**`fatal error: opencv2/opencv.hpp: No such file or directory`.** `libopencv-dev` is missing. If you built OpenCV yourself, tell `pkg-config` where it is:

```bash
export PKG_CONFIG_PATH=/usr/local/lib/pkgconfig:$PKG_CONFIG_PATH
```

**`error while loading shared libraries: libopencv_core.so`.** The system does not know the libraries you have just installed. Run `sudo ldconfig` or, if they are not in `/usr/local`, add their folder to `LD_LIBRARY_PATH`.

**`Could not find PCL`.** `libpcl-dev` is missing. If you built PCL yourself, give CMake its folder:

```bash
cmake -B vision_examples/build -DPCL_DIR=/usr/local/share/pcl-<version>
```

**The example does not find its image.** It was launched from another folder: see [Run](#run). If you gave it only the name of an image of `data/`, without its path, `OPENCV_SAMPLES_DATA_PATH` is not set: see [the data path](#data).

**The camera does not open.** Check that `ls /dev/video*` shows it and that your user is in the `video` group (`sudo usermod -aG video $USER`, then log out and in again).

**The PCL window does not open or closes by itself.** It is usually the graphics driver, above all in virtual machines and remote sessions. Try drawing without it:

```bash
export LIBGL_ALWAYS_SOFTWARE=1
```

**CUDA is not detected when building OpenCV.** `nvcc` has to be in the `PATH`:

```bash
export PATH=/usr/local/cuda/bin:$PATH
export LD_LIBRARY_PATH=/usr/local/cuda/lib64:$LD_LIBRARY_PATH
```
