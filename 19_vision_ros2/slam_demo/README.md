# slam_demo · robot_localization and StrataSLAM on a simulated robot

Maps a recording of a simulated robot with StrataSLAM and compares, by trajectory error, the camera alone, with wheel odometry and with an EKF, with and without a camera blackout.

Lab guide: [English](../../guides/en/19_vision_ros2.md#slam_demo) · Guion de prácticas: [español](../../guides/es/19_vision_ros2.md#slam_demo)

First time, from the repository root and with ROS 2 loaded: `19_vision_ros2/slam_demo/get_strataslam.sh` clones StrataSLAM v1.3.2 into `19_vision_ros2/strataslam` and exports the recording to `data/` in this folder. Running it again skips what is done; after an update of this repository that changes the version, it updates StrataSLAM and the recording, and never touches your maps. Each run saves its map in `maps/`, also here.

What to change, and where: launch arguments (blackout, odometry, sigmas) in [`launch/slam_demo.launch.py`](launch/slam_demo.launch.py), StrataSLAM's profiles in [`profiles/`](profiles/), the EKF in [`config/ekf.yaml`](config/ekf.yaml) and the node in [`src/sensor_prep.cpp`](src/sensor_prep.cpp). The guide details each one.
