#!/bin/bash
# Prepares everything slam_demo needs, inside this repository and only once:
#
#   19_vision_ros2/strataslam/       StrataSLAM v0.4.0, cloned from GitHub
#   19_vision_ros2/slam_demo/data/   the simulated recording (scenario S14, 97 s,
#                                    about 570 MB), its true trajectory and the
#                                    visual vocabulary of the simulator
#
# The maps of each run go to 19_vision_ros2/slam_demo/maps/. All three folders
# are ignored by git.
#
# StrataSLAM is not in the ROS 2 distributions, so it is built from source. In
# 19_vision_ros2/ it is part of the same colcon workspace as the packages of the
# chapter: one rosdep, one colcon build and one source, as for the rest. The
# colcon.meta at the repository root makes colcon build it in Release, which the
# mapping needs to keep up with the recording.
#
# Run it from anywhere, with ROS 2 loaded:
#
#   source /opt/ros/jazzy/setup.bash      # or /opt/ros/lyrical/setup.bash
#   19_vision_ros2/slam_demo/get_strataslam.sh
#
# Each step is skipped if it was already done, so running it again is safe.

set -e

STRATASLAM_VERSION=v0.4.0
SCENARIO=S14

ROOT=$(cd "$(dirname "$0")/../.." && pwd)
SRC="$ROOT/19_vision_ros2/strataslam"
DATA="$ROOT/19_vision_ros2/slam_demo/data"

if [ -z "$ROS_DISTRO" ]; then
  echo "ROS 2 is not loaded: run 'source /opt/ros/jazzy/setup.bash' (or lyrical) first." >&2
  exit 1
fi
cd "$ROOT"

echo "== 1/4 StrataSLAM $STRATASLAM_VERSION in 19_vision_ros2/strataslam"
if [ -d "$SRC/.git" ]; then
  echo "already there ($(git -C "$SRC" describe --tags 2>/dev/null || echo 'unknown version'))"
else
  git clone --depth 1 --branch "$STRATASLAM_VERSION" \
    https://github.com/EasyNavigation/StrataSLAM.git "$SRC"
fi

echo "== 2/4 Dependencies (asks for the sudo password)"
# StrataSLAM's own list first: rosdep does not know all of its packages
# (pybind11 and libjpeg-dev, for one), and this is the script its install
# guide and its CI use. Then rosdep, for the packages of the chapter.
"$SRC/scripts/install_deps.sh" ros
rosdep install --from-paths 19_vision_ros2 --ignore-src -r -y

echo "== 3/4 Build StrataSLAM and slam_demo (the first time takes a few minutes)"
colcon build --base-paths 19_vision_ros2 --packages-up-to slam_demo --symlink-install
source install/setup.bash

echo "== 4/4 The recording, in 19_vision_ros2/slam_demo/data"
if [ -d "$DATA/bag" ]; then
  echo "already there"
else
  ros2 run strataslam_ros strataslam_sim_export_bag "$SCENARIO" "$DATA" \
    --profile 19_vision_ros2/slam_demo/profiles/record.yaml
fi

echo
echo "Ready. In every new terminal, from $ROOT:"
echo "  source install/setup.bash"
echo "  ros2 launch slam_demo slam_demo.launch.py odometry:=wheels rate:=4"
