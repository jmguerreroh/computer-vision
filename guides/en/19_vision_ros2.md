# Chapter 19 · Vision in ROS 2

[Versión en español](../es/19_vision_ros2.md) · [Guide index](README.md)

Guide to the examples of chapter 19 of the book. Each section covers one package of the [`19_vision_ros2`](../../19_vision_ros2/) folder: what it does, how to run it, what output to expect, how it works and what to try next. Unlike the other chapters, there are no standalone programs here but ROS 2 packages: they are built with `colcon`, not with CMake, and started with `ros2 run` or `ros2 launch`, as the [installation guide](installation.md#ros2) explains. The commands are written from the root of the repository (see *Before you start*).

| Package | What it does | Book section |
|---------|--------------|--------------|
| [opencv_demo](#opencv_demo) | Turns each ROS image into a `cv::Mat` with `cv_bridge`, converts it to gray and publishes it again | *Complete example: an image processing node* |
| [transport_demo](#transport_demo) | The same node with `image_transport`: one publisher and one topic per wire format | *Publisher and subscriber* (image_transport) |
| [sync_demo](#sync_demo) | Pairs two cameras with `message_filters` and processes them in a single callback | *Complete example: synchronizing a stereo pair* |
| [launch_demo](#launch_demo) | Chains the `depth_image_proc` nodes that produce the cloud `pcl_demo` consumes | *Combining nodes with a launch file* |
| [pcl_demo](#pcl_demo) | Turns a `PointCloud2` into a `pcl::PointCloud` and back, with the gap for a PCL algorithm | *From PointCloud2 to pcl::PointCloud* |
| [slam_demo](#slam_demo) | Maps a simulated robot with StrataSLAM and compares what helps the camera: nothing, the wheels or an EKF | *Localization, mapping and sensor fusion* |

**Before you start.** The `colcon` workspace is the root of the repository: the folder `git clone` creates (`computer-vision`, unless you give it another name), the one that holds `README.md`, `data/` and `19_vision_ros2/`. It is not `19_vision_ros2`, and no separate `src/` folder is needed. Every command in this guide is typed from there, and `colcon` leaves its `build/`, `install/` and `log/` folders there, which git ignores. The packages are built all at once, or one by one with `--packages-select`:

```bash
cd ~/computer-vision                  # the repository root, wherever you cloned it
source /opt/ros/jazzy/setup.bash      # or /opt/ros/lyrical/setup.bash
rosdep install --from-paths 19_vision_ros2 --ignore-src -r -y
colcon build --base-paths 19_vision_ros2 --symlink-install
source install/setup.bash
```

`rosdep` warns that it does not know `strataslam_ros`. That is expected until StrataSLAM has been prepared (section [slam_demo](#slam_demo)), and `-r` makes it carry on with the rest.

`--base-paths` keeps `colcon` from descending into the rest of the repository, but it is a relative path. Run from any other folder, including from inside `19_vision_ros2`, `colcon` finds no package, builds nothing and exits without an error, with `Summary: 0 packages finished`. The failure shows up later, as `Package 'opencv_demo' not found`. The check is the final summary of `colcon build`, which must say `Summary: 6 packages finished`, or 11 once StrataSLAM is inside `19_vision_ros2` (section [slam_demo](#slam_demo)), or as many as you asked for with `--packages-select`.

`source install/setup.bash` also sources ROS 2, but it only holds for the terminal it is typed in. Every new terminal that runs a node needs it again, from the root or with the full path: `source ~/computer-vision/install/setup.bash`.

Every node works the same against a live camera or against a recording (`ros2 bag play`). With neither, `image_publisher`, which `rosdep` installs with the rest, publishes a still image from `data/` on the topic you ask for, which is how the outputs of the first three packages were obtained (ROS 2 Jazzy).

<a id="opencv_demo"></a>
## opencv_demo · The bridge to OpenCV

Code: [`opencv_demo`](../../19_vision_ros2/opencv_demo/src/opencv_processing.cpp)

This is the package the book builds step by step. It subscribes to `/color/image`, turns each image into a `cv::Mat` with `cv_bridge`, converts it to grayscale with OpenCV, at full resolution, and publishes the result on `/image_processed` with the header of the original image. Everything between the two conversions is ordinary OpenCV, the same code as in the earlier chapters.

### Build and run

```bash
colcon build --base-paths 19_vision_ros2 --packages-select opencv_demo --symlink-install
source install/setup.bash
ros2 run opencv_demo opencv_processing
```

Without a camera, in another terminal:

```bash
ros2 run image_publisher image_publisher_node data/fruits.jpg \
    --ros-args -r image_raw:=/color/image -p publish_rate:=10.0
```

The node opens no window. The result is shown by `ros2 run rqt_image_view rqt_image_view /image_processed`, and Ctrl+C stops the node.

### What to look at

```
$ ros2 run opencv_demo opencv_processing
[INFO] [...] [image_processing]: Image processing node initialized

$ ros2 topic echo --once /color/image --field encoding
bgr8
$ ros2 topic echo --once /image_processed --field encoding
mono8
$ ros2 topic echo --once /image_processed --field header
stamp:
  sec: ...
  nanosec: ...
frame_id: camera
$ ros2 topic hz /image_processed
average rate: 10.000
	min: 0.100s max: 0.100s std dev: 0.00020s window: 43
```

- **The node is called `image_processing`.** The executable is `opencv_processing`, but the node name is set by the constructor (`Node("image_processing")`), and that is the one in `ros2 node list` and in every log line.
- **The header goes through untouched.** The `frame_id` is that of the input image (`camera`, the one of `image_publisher`) and so is the timestamp: the result can be related to any other message of that camera. And it comes out at the rate it comes in, 10 Hz.
- **A depth image raises the exception.** Publishing a 2 × 2 depth image on `/color/image` (`encoding: 16UC1`, with `ros2 topic pub`), the callback catches it and the node stays alive:

  ```
  [ERROR] [...] [image_processing]: cv_bridge exception: [16UC1] is not a color format. but [bgr8] is. The conversion does not make sense
  ```

  With `encoding: 32FC1` it says the same. With an `rgb8` image, on the other hand, nothing happens: `cv_bridge` reorders the channels and the result comes out in `mono8`.
- **An incompatible QoS gives no error, but it does give a warning.** The node publishes best effort. A reliable subscriber (`ros2 topic echo --qos-reliability reliable /image_processed`) receives nothing, and both ends say so:

  ```
  [WARN] [...] [image_processing]: New subscription discovered on topic '/image_processed', requesting incompatible QoS. No messages will be sent to it. Last incompatible policy: RELIABILITY_QOS_POLICY
  [WARN] [...] [_ros2cli_...]: New publisher discovered on topic '/image_processed', offering incompatible QoS. No messages will be received from it. Last incompatible policy: RELIABILITY
  ```

### How it works

The subscriber and the publisher use `rclcpp::SensorDataQoS()`, which is best effort, like most camera drivers. The way into OpenCV is a single call:

```cpp
cv_bridge::CvImagePtr cv_bridge::toCvCopy(
    const sensor_msgs::msg::Image::ConstSharedPtr & source,
    const std::string & encoding = std::string());
```

- `source`: the received message.
- `encoding`: the encoding wanted in the `cv::Mat`. If it differs from that of the message, `cv_bridge` converts when the conversion makes sense (`rgb8` to `bgr8`) and throws `cv_bridge::Exception` when it does not (`16UC1` to `bgr8`). Empty, it leaves it as it comes.
- Returns a pointer to a `CvImage`, with the header, the encoding and the image (`->image`). `toCvCopy` copies the pixels, so the image can be modified without touching the message.

The output takes the way back:

```cpp
cv_bridge::CvImage(const std_msgs::msg::Header & header,
                   const std::string & encoding,
                   const cv::Mat & image = cv::Mat());
sensor_msgs::msg::Image::SharedPtr cv_bridge::CvImage::toImageMsg() const;
```

- `header`: the header of the original message, which keeps the timestamp and the frame.
- `encoding`: that of the `cv::Mat` handed over, `MONO8` here, because `cv::cvtColor` with `COLOR_BGR2GRAY` leaves a single channel.

### Things to try

1. Ask `toCvCopy` for `MONO8` and remove `cv::cvtColor`. Does it still work with a `bgr8` camera? And with a `16UC1` image?
2. Set the subscriber to `rclcpp::QoS(10).reliable()` and feed it with `image_publisher` and then with a best-effort publisher (`ros2 topic pub --qos-reliability best_effort ...`). In which of the two cases does the callback run, and which node gives the warning?
3. Publish the result with a new header (`this->now()`) instead of the original one. What changes in `ros2 topic echo --field header`, and what would happen to a node that had to pair that image with the depth one?
4. Replace `toCvCopy` with `toCvShare`. Why does it work the same here, and what would happen if the code modified `frame` in place?

<a id="transport_demo"></a>
## transport_demo · The same node, with transport

Code: [`transport_demo`](../../19_vision_ros2/transport_demo/src/transport_processing.cpp)

It repeats [opencv_demo](#opencv_demo) replacing the subscriber and the publisher with those of `image_transport`. The publisher advertises `/image_processed` and, next to it, one sub-topic per wire format that the installed transport plugins provide. The subscriber picks one of them by name, `raw` here.

### Build and run

```bash
colcon build --base-paths 19_vision_ros2 --packages-select transport_demo --symlink-install
source install/setup.bash
ros2 run transport_demo transport_processing
```

With `image_publisher` in another terminal, as in [opencv_demo](#opencv_demo), compare what each format weighs:

```bash
ros2 topic list | grep image_processed
ros2 topic bw /image_processed              # uncompressed
ros2 topic bw /image_processed/compressed   # JPEG
```

It opens no window either: `ros2 run rqt_image_view rqt_image_view --force-discover` lets you choose the sub-topic. Ctrl+C stops it.

### What to look at

```
[INFO] [...] [transport_processing]: Transport node initialized
[INFO] [...] [transport_processing]: Subscribed using 'raw' transport.
[INFO] [...] [FFMPEGPublisher]: using libav encoder: libx264
[WARN] [...] [transport_processing]: gop_size not set, defaulting to 10. This may severely affect lag and performance!

$ ros2 topic list | grep image_processed
/image_processed
/image_processed/compressed
/image_processed/compressedDepth
/image_processed/ffmpeg
/image_processed/theora
/image_processed/zstd

$ ros2 topic bw /image_processed
2.22 MB/s from 18 messages
	Message size mean: 0.25 MB min: 0.25 MB max: 0.25 MB
$ ros2 topic bw /image_processed/compressed
631.70 KB/s from 43 messages
	Message size mean: 72.85 KB min: 72.85 KB max: 72.85 KB
$ ros2 topic bw /image_processed/zstd
1.37 MB/s from 37 messages
	Message size mean: 0.18 MB min: 0.18 MB max: 0.18 MB
```

- **One publisher, six topics.** The node calls `advertise` only once. Each installed plugin adds its own, so the list depends on the machine (`ros2 run image_transport list_transports` tells which are there). The `ffmpeg` one is in a package of its own, `ffmpeg_image_transport`, that the steps of this guide do not install: without it there are five topics, and neither the `FFMPEGPublisher` line nor the `gop_size` warning appears.
- **The size depends on the scene.** The output image is `fruits.jpg` in gray, 512 × 480 bytes (0.25 MB). JPEG brings it to about 73 KB, and `zstd`, which loses nothing, only to 0.18 MB. A scene with more texture or more noise would give other ratios, and measuring them on your own images is the only way to decide. The rate (MB/s) varies from one measurement to the next, the message size does not.
- **"Subscribed" does not mean an image has arrived.** The line is written when the subscription is created, before anything is received, and only reports the chosen transport.
- **The `gop_size` warning comes from the `ffmpeg` plugin**, which is created with the publisher even if nobody subscribes to that sub-topic. It is not an error of the node.

### How it works

`image_transport` needs a `shared_ptr` to the node, which does not exist yet inside the constructor. That is why the subscriber and the publisher are created in `initialize()`, which `main` calls after constructing the node. The subscription (Jazzy signature):

```cpp
image_transport::Subscriber image_transport::create_subscription(
    rclcpp::Node * node,
    const std::string & base_topic,
    const image_transport::Subscriber::Callback & callback,
    const std::string & transport,
    rmw_qos_profile_t custom_qos = rmw_qos_profile_default,
    rclcpp::SubscriptionOptions options = rclcpp::SubscriptionOptions());
```

- `base_topic`: the base topic, `/color/image`. The actual topic depends on the transport: with `compressed` it would be `/color/image/compressed`.
- `transport`: the format to receive (`raw`, `compressed`...). If its plugin is not installed, it throws `TransportLoadException`, which the node catches.
- `custom_qos`: `rmw_qos_profile_sensor_data` here, best effort.

On Lyrical, the API takes the node interface (`*this`) and the QoS as an `rclcpp::QoS`. The code picks one or the other depending on whether the header `image_transport/node_interfaces.hpp` exists, and builds on both without warnings. The publisher:

```cpp
image_transport::Publisher image_transport::ImageTransport::advertise(
    const std::string & base_topic, uint32_t queue_size, bool latch = false);
```

- `base_topic`: `image_processed`, without a slash, which in the root namespace ends up as `/image_processed`. Each plugin adds its sub-topic under it.
- `queue_size`: 1, the queue of the publisher.

The callback uses `cv_bridge::toCvShare` instead of `toCvCopy`: it shares the pixels of the message without copying them, which is enough because `cv::cvtColor` writes to another matrix.

### Things to try

1. Ask the subscriber for the `compressed` transport instead of `raw`. Which topic does it subscribe to now, and what must the camera publish for anything to arrive?
2. Measure `ros2 topic bw` with a live camera or with a very noisy image. Does the ratio between `raw` and `compressed` hold?
3. Find the parameters of the `compressed` plugin with `ros2 param list /transport_processing` and lower the JPEG quality. How much does the size drop, and from what quality is it visible in `rqt_image_view`?
4. Look at the `compressedDepth` sub-topic. What should happen when a `mono8` image is published on it, and what kind of image is it meant for?

<a id="sync_demo"></a>
## sync_demo · Two cameras at once

Code: [`sync_demo`](../../19_vision_ros2/sync_demo/src/sync_processing.cpp)

It subscribes to `/left/image` and `/right/image` with `message_filters` and an `ApproximateTime` policy, which delivers both images already paired by their timestamps in a single callback. The callback shows them in two windows. It is the runnable version of the synchronization diagram of the book.

### Build and run

```bash
colcon build --base-paths 19_vision_ros2 --packages-select sync_demo --symlink-install
source install/setup.bash
ros2 run sync_demo sync_processing
```

Without a stereo camera, two `image_publisher` nodes (each in its own terminal, with a different node name) act as left and right:

```bash
ros2 run image_publisher image_publisher_node data/aloe_left.jpg \
    --ros-args -r __node:=left_pub -r image_raw:=/left/image -p publish_rate:=10.0
ros2 run image_publisher image_publisher_node data/aloe_right.jpg \
    --ros-args -r __node:=right_pub -r image_raw:=/right/image -p publish_rate:=10.0
```

The *Left Image* and *Right Image* windows open with the first pair. They do not respond to the keyboard (`cv::waitKey(1)` only refreshes them): Ctrl+C in the terminal stops the node and closes them.

### What to look at

```
[INFO] [...] [sync_processing]: Synchronizer node initialized

$ ros2 node info /sync_processing
/sync_processing
  Subscribers:
    /left/image: sensor_msgs/msg/Image
    /parameter_events: rcl_interfaces/msg/ParameterEvent
    /right/image: sensor_msgs/msg/Image
...
```

- **The console says nothing per pair.** The proof that the synchronizer pairs is the two windows: they do not open until the first pair is formed. If they do not appear, none has arrived.
- **The two publishers are not synchronized.** Each `image_publisher` stamps its images with its own timer, so the timestamps never match exactly. Even so, the windows open: `ApproximateTime` pairs the closest ones.
- **Two subscriptions, one callback.** `ros2 node info` lists the two `message_filters` subscriptions as ordinary subscriptions of the node.

### How it works

Each camera has its `message_filters::Subscriber`, with the sensor-data QoS. From Kilted on (rclcpp 29) it takes it as an `rclcpp::QoS`, and up to Jazzy as an `rmw_qos_profile_t`. The code picks the form with `RCLCPP_VERSION_GTE`. Both subscribers go into a synchronizer:

```cpp
using SyncPolicy = message_filters::sync_policies::ApproximateTime<
    sensor_msgs::msg::Image, sensor_msgs::msg::Image>;

message_filters::Synchronizer<SyncPolicy>(const SyncPolicy & policy, F0 & f0, F1 & f1);
```

- `policy`: the policy, built with the size of its queue, `SyncPolicy(10)`: how many messages of each topic it keeps while it looks for a pair.
- `f0`, `f1`: the two subscribers, in the order in which they reach the callback.

`registerCallback` gives it the callback, which receives both images at once (`left`, `right`). Inside, `cv_bridge::toCvShare` turns them into `cv::Mat` without copying them and `cv::imshow` shows them.

### Things to try

1. Drop the queue to `SyncPolicy(1)` and count the pairs with a counter in the callback. With both images at 10 Hz, are any lost compared with the queue of 10? When would a queue of 1 fall short?
2. Switch the policy to `ExactTime` with the two `image_publisher` nodes. Does the callback run? What would a real stereo pair need for it to run?
3. Publish the left image at 10 Hz and the right one at 3 Hz. At what rate does the callback run, and which left images are discarded?
4. Limit the maximum gap of a pair with the policy's `setMaxIntervalDuration`. What value stops pairing the images of the previous point?

<a id="launch_demo"></a>
## launch_demo · A launch file for the depth chain

Code: [`launch_demo`](../../19_vision_ros2/launch_demo/launch/depth_processing.launch.py)

It has no code of its own: it is a launch file that starts two `depth_image_proc` nodes with their remappings already written. `convert_metric` turns the depth from millimeters (`16UC1`) into meters (`32FC1`), and `point_cloud_xyzrgb` back-projects each pixel with the matrix *K* of the camera and gives it the color of the homologous pixel. The result is the cloud on `/stereo/points` that [pcl_demo](#pcl_demo) consumes.

### Build and run

```bash
colcon build --base-paths 19_vision_ros2 --packages-select launch_demo --symlink-install
source install/setup.bash
ros2 launch launch_demo depth_processing.launch.py
ros2 launch launch_demo depth_processing.launch.py --show-args    # its arguments
```

It expects the raw depth on `/stereo/depth` and the color image, rectified and registered on the depth one, on `/color/image`, with its `CameraInfo` on `/color/camera_info`: the node looks for it next to the color image. If the camera uses other names, the arguments `depth_topic`, `rgb_topic` and `points_topic` change them (for example, `depth_topic:=/camera/depth/image_raw`). Ctrl+C stops both nodes.

**Without an RGB-D camera**, the recording of [slam_demo](#slam_demo) does the job. `19_vision_ros2/slam_demo/get_strataslam.sh` leaves it in `slam_demo/data` (569 MB), and its topics are given as arguments:

```bash
# terminal 1
ros2 launch launch_demo depth_processing.launch.py \
    depth_topic:=/camera/aligned_depth_to_color/image_raw \
    rgb_topic:=/camera/color/image_raw
# terminal 2
ros2 bag play 19_vision_ros2/slam_demo/data/bag --loop
```

`/stereo/points` then carries a cloud of 320 × 240 points up to 15 times per second, the rate of the recording. It comes out in gray because the simulated camera publishes its image in `mono8`, and its depth is already in `32FC1`. The warning `Ignoring a topic '/strataslam/features'` is harmless: that topic is not used here.

### What to look at

In this test, a small script published at 5 Hz, as a driver would, the first color and depth pair of `data/tum_rgbd/rgbd_dataset_freiburg1_desk`, with the depth converted to millimeters (TUM stores it with 5000 units per meter) and its `CameraInfo`.

```
[INFO] [launch]: All log files can be found below /home/.../.ros/log/...
[INFO] [launch]: Default logging verbosity is set to INFO
[INFO] [convert_metric_node-1]: process started with pid [...]
[INFO] [point_cloud_xyzrgb_node-2]: process started with pid [...]
[convert_metric_node-1] [INFO] [...] [FFMPEGPublisher]: using libav encoder: libx264
[convert_metric_node-1] [WARN] [...] [convert_metric]: gop_size not set, defaulting to 10. This may severely affect lag and performance!
```

And the first time, with the color image published best effort:

```
[point_cloud_xyzrgb_node-2] [WARN] [...] [point_cloud_xyzrgb]: New publisher discovered on topic '/color/image', offering incompatible QoS. No messages will be sent to it. Last incompatible policy: RELIABILITY_QOS_POLICY
[point_cloud_xyzrgb_node-2] [WARN] [...] [point_cloud_xyzrgb]: New publisher discovered on topic '/color/camera_info', offering incompatible QoS. No messages will be sent to it. Last incompatible policy: RELIABILITY_QOS_POLICY
```

- **One file, two processes.** Each node starts in its own process, with its own `pid`, and `output='screen'` prefixes each line with the process name.
- **The `gop_size` warning shows up again** if `ffmpeg_image_transport` is installed. `convert_metric` publishes through `image_transport`, like [transport_demo](#transport_demo), and the `ffmpeg` plugin is created with it.
- **`point_cloud_xyzrgb` subscribes to the color image as reliable.** With the color image best effort, no cloud came out, only these warnings. With the color image reliable, the 640 × 480 cloud reached `pcl_demo`. It is the combination that fails in the QoS figure of the book, now between nodes that are not ours. This happens on Jazzy: on Lyrical the node subscribes best effort, and neither the warnings nor the problem appear.

### How it works

Each node is a `Node` action of `launch_ros`:

```python
launch_ros.actions.Node(package='depth_image_proc',
                        executable='convert_metric_node',
                        name='convert_metric',
                        remappings=[('image_raw', depth_topic), ...],
                        output='screen')
```

- `package`, `executable`: the same that would be typed after `ros2 run`.
- `name`: the node name, which replaces the one the executable brings.
- `remappings`: (internal name, actual name) pairs, what `ros2 run` would write as `-r image_raw:=/stereo/depth`. The link between the two nodes is the intermediate topic `/stereo/converted_depth`: output (`image`) of `convert_metric` and input (`depth_registered/image_rect`) of `point_cloud_xyzrgb`.
- `output='screen'`: the node log goes to the terminal and not only to the file in `~/.ros/log`.

The actual topic names are arguments (`DeclareLaunchArgument`), read with `LaunchConfiguration`, that can be changed at launch time without touching the file. `convert_metric` leaves the depth in meters (`32FC1`), the format REP 118 recommends. `point_cloud_xyzrgb` would also accept the `16UC1` one in millimeters.

### Things to try

1. Start both nodes by hand with `ros2 run ... --ros-args -r ...`, as in the book. Which remapping is easiest to forget, and what symptom does it give?
2. Add a third node, `point_cloud_xyz_node`, that publishes the cloud without color on `/stereo/points_xyz`. Which remappings does it need, and how much does its cloud weigh compared with the color one?
3. If the camera already gave depth in meters (`32FC1`), which node would be left over and what would have to change in the file?
4. Put both nodes in a `ComposableNodeContainer`. What would that gain for a cloud of almost 10 MB per message?

<a id="pcl_demo"></a>
## pcl_demo · From the cloud to processing

Code: [`pcl_demo`](../../19_vision_ros2/pcl_demo/src/pcl_processing.cpp)

It receives a `sensor_msgs/msg/PointCloud2` cloud on `/stereo/points`, converts it to a `pcl::PointCloud<pcl::PointXYZRGB>` with `pcl_conversions`, converts it back and publishes it on `/pcl_processed` with the original header. As it stands, it does not modify the cloud: the gap between the two conversions is where any PCL algorithm of chapter 15 fits (filtering, segmentation, ICP...).

### Build and run

```bash
colcon build --base-paths 19_vision_ros2 --packages-select launch_demo pcl_demo --symlink-install
source install/setup.bash
ros2 launch launch_demo depth_processing.launch.py    # terminal 1: produces /stereo/points
ros2 run pcl_demo pcl_processing                       # terminal 2
```

The input cloud is produced by [launch_demo](#launch_demo) from an RGB-D camera or a recording. The node opens no window: the cloud is shown in RViz2 (topic `/pcl_processed`, with the *Fixed Frame* set to the `frame_id` of the cloud). On Jazzy, also open the *Topic* of the display and set its *Reliability Policy* to *Best Effort*: RViz2 asks for a reliable topic and the node publishes best effort, so the view would stay empty. On Lyrical it is not needed. Ctrl+C stops it.

### What to look at

With the same data as in [launch_demo](#launch_demo):

```
[INFO] [...] [pcl_processing]: PCL processing node initialized

$ ros2 topic echo --once /pcl_processed --no-arr
A message was lost!!!
	total count change:1
	total count: 1---
...
header:
  stamp:
    sec: ...
    nanosec: ...
  frame_id: camera
height: 480
width: 640
fields: '<sequence type: sensor_msgs/msg/PointField, length: 4>'
is_bigendian: false
point_step: 32
row_step: 20480
data: '<sequence type: uint8, length: 9830400>'
is_dense: false
```

- **The cloud is organized.** It has the shape of the image, 480 rows by 640 columns, with one point per pixel, including those without depth. Those are NaN, which is why `is_dense` is false.
- **Four fields, 32 bytes per point.** The fields are `x`, `y`, `z` and `rgb` (at offsets 0, 4, 8 and 16), four `float` values that would take 16 bytes, but `pcl::PointXYZRGB` is aligned to 16 and leaves gaps. Each cloud thus weighs about 9.8 MB. The input one, `/stereo/points`, has the same layout. That is the output on Jazzy. On Lyrical, `/pcl_processed` comes out without the gaps: 16 bytes per point, with `rgb` at offset 12, and half the size. `/stereo/points` still has 32.
- **Large messages get lost.** `ros2 topic echo` reported three lost messages before receiving one, and `ros2 topic hz /stereo/points` measured an average of 2.6 Hz for clouds published at 5 Hz. On Lyrical it is worse: with its default transport, Fast DDS often drops large best-effort messages, and a 640×480 cloud can take tens of seconds to arrive, or never arrive, while a small one arrives at once. Enabling the large-data mode of Fast DDS, with `export FASTDDS_BUILTIN_TRANSPORTS=LARGE_DATA` in every terminal that runs a node, fixes it: over five runs each, 4 of 5 clouds arrived without it, after 7 to 55 s, and 5 of 5 with it, in 1 to 2 s. Jazzy does not show this.

### How it works

The node subscribes and publishes with `rclcpp::SensorDataQoS()`. Both conversions are templates of `pcl_conversions`:

```cpp
template<typename T>
void pcl::fromROSMsg(const sensor_msgs::msg::PointCloud2 & cloud, pcl::PointCloud<T> & pcl_cloud);

template<typename T>
void pcl::toROSMsg(const pcl::PointCloud<T> & pcl_cloud, sensor_msgs::msg::PointCloud2 & cloud);
```

- `cloud`: the ROS message. `fromROSMsg` looks in its `fields` for the fields that the point type `T` has and copies them, and `toROSMsg` writes the `fields` from `T`.
- `pcl_cloud`: the PCL cloud, of `pcl::PointXYZRGB` here.

After `toROSMsg`, the node copies the original header into the output (`output.header = msg->header`). The PCL header stores the timestamp in microseconds, and copying the original one keeps it exact.

### Things to try

1. Put a `pcl::VoxelGrid` between the two conversions (chapter 15), with 1 cm and 5 cm leaves. How many points are left in each case, and how much does each message weigh now (`ros2 topic bw`)?
2. After that filter, is the cloud still organized? Look at `height` and `width` in the output.
3. Change the point type to `pcl::PointXYZ`. What does `fromROSMsg` do with the `rgb` field, and how much does each point take now?
4. Remove the line that copies the header. What changes in `ros2 topic echo --once /pcl_processed --field header`?

<a id="slam_demo"></a>
## slam_demo · robot_localization and StrataSLAM on a simulated robot

Code: [`slam_demo`](../../19_vision_ros2/slam_demo/src/sensor_prep.cpp)

A ground robot drives a closed loop around one floor of a simulated building with an RGB-D camera, wheel odometry and an IMU. The package maps that recording with StrataSLAM and lets you choose what helps the camera:

| `odometry:=` | Motion prior of StrataSLAM |
|---|---|
| `none` | nothing: the camera alone |
| `wheels` | the wheel odometry |
| `ekf` | wheels and gyroscope fused by `robot_localization` (`config/ekf.yaml`) |

It can also blind the camera for a while (`blackout_duration:=`) and switch loop closure off (`loop_closure:=false`). Each run saves a map, and `strataslam eval` compares its trajectory with the true one (ATE).

### Build and run

Requirements:

- `robot_localization`, which the `rosdep install` of *Before you start* installs (or `sudo apt install ros-${ROS_DISTRO}-robot-localization`).
- StrataSLAM (Apache-2.0), version 1.3.2, the one the script downloads and the one the figures of this guide were measured with. Below 0.4.0 it does not work: its launch file does not shut down cleanly when another one includes it, as here. It is not in the ROS 2 distributions, so it is built from its sources.
- The simulated recording, which StrataSLAM itself exports.

The last two are prepared, once, by the script `19_vision_ros2/slam_demo/get_strataslam.sh`, which leaves everything inside this repository, next to the package:

| Folder | What it holds | Who fills it |
|---|---|---|
| `19_vision_ros2/strataslam/` | StrataSLAM v1.3.2's sources (about 45 MB; built, about 100 MB more, in `build/` and `install/`) | the script |
| `19_vision_ros2/slam_demo/data/` | the recording (`bag/`, about 570 MB), the robot's true trajectory (`trajectory.tum`) and the simulator's visual vocabulary (`vocab.bin`) | the script |
| `19_vision_ros2/slam_demo/maps/` | one map per run, in a folder named after the date and time (about 23 MB each) | `slam_demo.launch.py`, at the end of each run |

git ignores all three. `git clean -xfd` deletes them, recording and maps included.

```bash
cd ~/computer-vision                          # the repository root
source /opt/ros/jazzy/setup.bash              # or /opt/ros/lyrical/setup.bash
19_vision_ros2/slam_demo/get_strataslam.sh    # once: a few minutes
source install/setup.bash

# One run (rate:=4 plays it four times faster, with the same result)
ros2 launch slam_demo slam_demo.launch.py odometry:=wheels rate:=4
strataslam eval $(ls -dt 19_vision_ros2/slam_demo/maps/*/ | head -1) --gt 19_vision_ros2/slam_demo/data
```

The script takes four steps and skips those already done, so it is safe to run again:

1. Clones StrataSLAM v1.3.2 into `19_vision_ros2/strataslam`. If the folder is already there with another version, it switches it to this one. If it has changes of yours, it says so and stops without touching anything.
2. Installs its dependencies: first StrataSLAM's, with the `scripts/install_deps.sh ros` that StrataSLAM itself ships (`rosdep` does not know all of them), and then the chapter's, with the same `rosdep install` as *Before you start*. It asks for the `sudo` password.
3. Builds StrataSLAM and `slam_demo` with `colcon`.
4. Exports the simulated recording (scenario S14, 97 s) to `19_vision_ros2/slam_demo/data`, and writes in `exported_with.txt` which version did it. If the recording there comes from another one, it exports it again, and replaces the old one only when the new one is complete. It never touches the maps in `maps/`.

Since StrataSLAM is inside `19_vision_ros2`, it is part of the same workspace as the rest of the chapter. The `colcon build` and the `source install/setup.bash` of *Before you start* already include it, and there is no second workspace to load. It is always built in `Release` and without its tests, even when the `colcon build` does not ask for it, because of the `colcon.meta` file at the repository root, which `colcon` reads from the folder it is started in. Without optimization, the mapping cannot keep up with the recording, and the example does not need the tests, which make the first build much longer.

If `ros2 pkg prefix strataslam_ros` answers `Package not found`, that terminal is missing the `source install/setup.bash`, or the script did not finish.

The launch file looks for the recording and the maps folder in the package, in `19_vision_ros2/slam_demo`, wherever it is started from, and prints both paths when it starts. `data:=` and `maps:=` give it others, for instance a recording already exported somewhere else.

The launch file ends on its own when the recording ends. StrataSLAM then saves the map in `19_vision_ros2/slam_demo/maps/<date>_<time>/` and prints that folder, on a line that starts with `save_map:`.

**Seeing it.** While the map is being built, add `rviz:=true`:

```bash
ros2 launch slam_demo slam_demo.launch.py odometry:=none blackout_duration:=10 rate:=2 rviz:=true
```

RViz2 opens with `config/slam_demo.rviz`: the cloud of the current floor colored by height, that floor's trajectory in blue, the robot as an orange arrow and, in magenta, what the camera sees at each moment (it stops changing during the blackout). With `rviz:=true` the launch file does not stop when the recording ends: it saves the map (`~/save_map`) and leaves RViz2 open to look at it. Closing RViz2 stops everything.

A saved map, with all its floors:

```bash
ros2 launch slam_demo view_map.launch.py                     # the latest in 19_vision_ros2/slam_demo/maps
ros2 launch slam_demo view_map.launch.py map:=19_vision_ros2/slam_demo/maps/<folder>
```

`pcd_to_pointcloud` (from `pcl_ros`) publishes the map's `global_cloud.pcd` on `/cloud_pcd`, and RViz2 shows it with `config/saved_map.rviz`. After a ten-second blackout with no odometry and `loop_closure:=false`, the second piece of the map starts where the first one ended, about 10 m behind where the robot really is (what it traveled blind), and the walls that cross that direction appear twice. With loop closure, the two pieces end up joined and the map comes out right.

Without a screen (a remote machine), RViz2 cannot open, but the numbers of `strataslam eval` are the same.

### What can be changed, and where

Everything this package lets you try is changed in one of these three ways. Paths are from the repository root, and edits always go in `19_vision_ros2/slam_demo`, never in `install/`: what is there are links to these files, or copies that the next `colcon build` overwrites.

**1. Launch arguments.** They go on the `ros2 launch` line itself, for instance `ros2 launch slam_demo slam_demo.launch.py odometry:=none blackout_duration:=10`, and apply to that run only: nothing is edited or rebuilt. Their defaults are in `19_vision_ros2/slam_demo/launch/slam_demo.launch.py`, in the function `generate_launch_description()`, and `ros2 launch slam_demo slam_demo.launch.py --show-args` lists them.

| Argument | Default | What it changes |
|---|---|---|
| `odometry:=` | `wheels` | StrataSLAM's motion prior: `none`, `wheels` or `ekf`. It picks the profile (see below) |
| `blackout_start:=` | `30.0` | Second, counted from the first image, at which the camera goes blind |
| `blackout_duration:=` | `0.0` | How many seconds the blackout lasts. With `0` there is none |
| `loop_closure:=` | `true` | With `false`, StrataSLAM gets no visual vocabulary and closes no loops |
| `wheel_sigma_v:=` | `0.02` | Declared error of the wheel speed, in m/s |
| `wheel_sigma_w:=` | `0.02` | Declared error of the wheel turn rate, in rad/s |
| `gyro_sigma:=` | `0.005` | Declared error of the gyroscope, in rad/s |
| `rate:=` | `1.0` | Playback rate of the recording. It does not change the result |
| `rviz:=` | `false` | With `true`, shows the map in RViz2 while it is built |
| `viewer:=` | `false` | With `true`, also opens StrataSLAM's live view, in Rerun |
| `data:=` | `19_vision_ros2/slam_demo/data` | Where to read the recording from |
| `maps:=` | `19_vision_ros2/slam_demo/maps` | Where to save each map |

The blackout and the three sigmas are applied by the `sensor_prep` node: the launch file passes them as parameters, and the node declares them at the start of its constructor, in `19_vision_ros2/slam_demo/src/sensor_prep.cpp`.

**2. Configuration files (YAML).** They are edited and saved. With `--symlink-install`, as in *Before you start*, the change applies from the next run, without rebuilding.

| File | What it controls |
|---|---|
| `19_vision_ros2/slam_demo/profiles/camera.yaml` | StrataSLAM's profile with `odometry:=none` |
| `19_vision_ros2/slam_demo/profiles/camera_wheels.yaml` | The profile with `odometry:=wheels` |
| `19_vision_ros2/slam_demo/profiles/camera_ekf.yaml` | The profile with `odometry:=ekf` |
| `19_vision_ros2/slam_demo/profiles/record.yaml` | Only to export the recording: not used when mapping |
| `19_vision_ros2/slam_demo/config/ekf.yaml` | The `robot_localization` filter with `odometry:=ekf`: which sensors go in and which variables of each are fused |
| `19_vision_ros2/slam_demo/config/slam_demo.rviz` | What RViz2 shows with `rviz:=true` |
| `19_vision_ros2/slam_demo/config/saved_map.rviz` | What RViz2 shows with `view_map.launch.py` |

Each profile writes only the options that differ from StrataSLAM's defaults. To change another one, add it to its section. For instance, the time without images after which StrataSLAM opens a new session is `tracking_loss_timeout`, under `multifloor:` (2.0 s by default). The full list, with the defaults, is in StrataSLAM's profile documentation, which the script leaves in `19_vision_ros2/strataslam/docs/user/profile-options.md`. `output.map_dir` needs no editing: the launch file replaces it with `maps:=` on every run.

**3. The node's code.** `19_vision_ros2/slam_demo/src/sensor_prep.cpp` derives the wheel speed, fills in the covariances and drops the images during the blackout. After editing it, rebuild the package:

```bash
colcon build --base-paths 19_vision_ros2 --packages-select slam_demo --symlink-install
```

### What to look at

On start-up, the launch file prints where it reads the recording from and where it will save the map, and `sensor_prep` the sigmas it will declare and, if one was asked for, when the blackout will be:

```
[INFO] [launch.user]: recording: /home/<user>/computer-vision/19_vision_ros2/slam_demo/data
[INFO] [launch.user]: maps: /home/<user>/computer-vision/19_vision_ros2/slam_demo/maps
[INFO] [...] [sensor_prep]: wheels: sigma_v 0.020 m/s, sigma_w 0.020 rad/s; gyro 0.0050 rad/s
[INFO] [...] [sensor_prep]: camera blackout from 30.0 s to 40.0 s
```

Three warnings from StrataSLAM are normal here. `camera: nothing received on ...` shows up at the start, because the recording begins a few seconds later. `camera: silent for ...` and `camera: 150 message(s) never reached the node ...` come with the blackout (and the first one, also when the recording ends): they are the images that `sensor_prep` dropped.

Measured with StrataSLAM v1.3.2 and the commands above (`rate:=4`), 3 to 12 runs per row:

| Run | ATE, median | ATE, worst | Sessions | Runs |
|---|---|---|---|---|
| any `odometry:=`, no blackout | 0.013 m | 0.013 m | 1 | 9 |
| `odometry:=none` or `wheels`, no blackout, `loop_closure:=false` | 0.031 m | 0.031 m | 1 | 6 |
| `odometry:=ekf`, no blackout, `loop_closure:=false` | 0.074 m | 0.074 m | 1 | 9 |
| `odometry:=none blackout_duration:=1.9` | 0.015 m | 0.016 m | 1 | 6 |
| `odometry:=none blackout_duration:=3` | 0.080 m | 0.090 m | 2, joined by loop closures | 4 |
| `odometry:=none blackout_duration:=10` | 0.057 m | 0.058 m | 2, joined by loop closures | 12 |
| `odometry:=none blackout_duration:=10 loop_closure:=false` | 4.7 m | 4.7 m | 2, never joined | 12 |
| `odometry:=wheels blackout_duration:=10` | 0.018 m | 0.023 m | 1 | 3 |
| `odometry:=ekf blackout_duration:=10` | 0.022 m | 0.022 m | 1 | 3 |

- **While the camera sees, the prior does not matter.** The wheels only predict where the next frame will be, and the camera corrects it at once. The difference with and without loop closure is that of the chapter 15 figure on visual odometry before and after closing the loop.
- **During a blackout, it is all that matters.** With the camera alone, a blackout clearly longer than two seconds (`multifloor.tracking_loss_timeout`) makes the log say `tracking lost: new session` when the images come back, and the map goes on in a second piece that starts from scratch, tied to the first only by a "bridge" whose uncertainty grows with the blind time. What joins the two pieces are the loop closures at the end of the loop, when the robot comes back to the starting area: with a 3 or a 10 second blackout the map ends up whole and the ATE stays in centimeters. Without the vocabulary (`loop_closure:=false`) nothing joins them, the second piece stays where the bridge left it, and the ATE jumps to meters. With the wheels, or the filter, the pose is carried through the ten seconds, no session is opened, and the map stays whole without needing any closure. It is the stretch without visual odometry of the chapter 16 figure on sensor fusion with an EKF, now on a complete system.
- **One level.** The profiles use `multifloor.mode: planar`: without an IMU or a barometer, StrataSLAM cannot tell a lost camera from a ride in an elevator, and in its default mode it would file the second piece as a new floor 3 m above.
- **Without loop closure, nothing corrects an error.** With the filter and `loop_closure:=false`, 6 of the 9 runs give 0.074 m and the other 3, the same 0.031 m as the wheels. The trajectories are identical up to the last corner, where in the first six the visual odometry gets the turn wrong by 1.1°, and that error is carried to the end. With the vocabulary, the closures correct it and the three options end up the same.
- Playback is live, so two identical runs are not identical: with loop closure, they usually differ by a few millimeters, and by a centimeter at most after a blackout without wheels. Compare differences larger than that. The recording takes a few seconds to start (`--delay` in the launch file) so that its beginning is not lost: without that wait, the first 12 s were sometimes missing, and the map of the ten-second blackout could end up in two pieces.

### How it works

- `sensor_prep` sits between the recording and the other nodes (the launch plays the recording with its topics under `/raw`):
  - From the wheels, `robot_localization` fuses the velocity, not the pose. The node obtains it by differentiating the pose, as the driver of a real base does with its encoders: that gives `v` and `ω`.
  - The simulator declares the exact covariance of the noise it adds, which is not known for a real sensor, and for the gyroscope only that of the noise (0.0024 rad/s), without the bias. The node replaces it: it fills the covariance of the wheels and the gyroscope from the parameters `wheel_sigma_v`, `wheel_sigma_w` and `gyro_sigma`: that is the `R` of each sensor.
  - The camera topics go through generic subscriptions, without being deserialized, and are dropped during the blackout.
- `config/ekf.yaml` is the listing of the book with two sensors. There is no `odom1`: the camera goes to StrataSLAM, which receives the filter's output. Feeding its visual odometry back into the filter would count the camera twice.
- `config/slam_demo.rviz` and `config/saved_map.rviz` are the two RViz2 views, and `launch/view_map.launch.py` shows a saved map.
- `profiles/` holds one StrataSLAM profile per `odometry:=` value, plus `record.yaml`, used only to export the recording.
- StrataSLAM starts through its own launch file (`strataslam.launch.py`), so `viewer:=true` opens its live view in Rerun as well.
- Every node runs on the clock of the recording (`use_sim_time`), which is why `rate:=` does not change the result.

### Things to try

1. Try other blackout lengths (`blackout_duration:=1`, `2`, `2.5`, `3`, `10`) with `odometry:=none`. From what length does a new session open (`multifloor.tracking_loss_timeout`, see *What can be changed, and where*)? With `2.1`, run it several times: why is the result not always the same? Repeat the ten-second blackout with `loop_closure:=false`: what was joining the two pieces before?
2. Change `multifloor.mode` to `floors` in `19_vision_ros2/slam_demo/profiles/camera.yaml` and repeat the ten-second blackout. Open the map with `view_map.launch.py`: where is the second piece, and why?
3. With `odometry:=ekf` and the blackout, declare the gyroscope perfect (`gyro_sigma:=0.0001`) or useless (`gyro_sigma:=1.0`), and do the same with `wheel_sigma_w`. Run each value three times. Does the ATE change by more than the run-to-run noise? Why might ten seconds be too short for it to show?
4. Record `/odometry/filtered` during a blackout run (`ros2 bag record`) and plot it against `19_vision_ros2/slam_demo/data/trajectory.tum`, with honest and with wrong sigmas.
5. Move the blackout to another moment (`blackout_start:=`), on a straight stretch and in a turn. Does it matter whether the robot is turning when the camera goes blind?

---

[Guide index](README.md) · [Versión en español](../es/19_vision_ros2.md)
