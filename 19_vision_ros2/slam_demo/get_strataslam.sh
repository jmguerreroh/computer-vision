#!/bin/bash
# Prepares everything slam_demo needs, inside this repository and only once:
#
#   19_vision_ros2/strataslam/       StrataSLAM v1.3.2, cloned from GitHub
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
# Each step is skipped if it was already done, so running it again is safe. If
# this repository moves to another version of StrataSLAM, running it again brings
# that version and exports the recording again, because the simulator changes
# with it. It stops, without touching anything, if the StrataSLAM folder has
# changes of yours, and it never deletes maps.

set -e

# Always a release tag, never a branch: the guide and the book quote errors
# measured with this version
STRATASLAM_VERSION=v1.3.2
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
if [ ! -d "$SRC/.git" ]; then
  git clone --depth 1 --branch "$STRATASLAM_VERSION" \
    https://github.com/EasyNavigation/StrataSLAM.git "$SRC"
else
  # The release checked out, empty if the folder is not exactly at one
  current=$(git -C "$SRC" describe --tags --exact-match 2>/dev/null || true)
  if [ "$current" = "$STRATASLAM_VERSION" ]; then
    echo "already there ($current)"
  elif [ -z "$current" ] || [ -n "$(git -C "$SRC" status --porcelain)" ]; then
    echo "$SRC is not at $STRATASLAM_VERSION, and it has local changes or commits:" >&2
    git -C "$SRC" log -1 --oneline >&2
    git -C "$SRC" status --short >&2
    echo "Nothing was changed. Save your work elsewhere, or rename the folder, and run this again." >&2
    exit 1
  else
    echo "updating $current to $STRATASLAM_VERSION"
    git -C "$SRC" fetch --depth 1 origin tag "$STRATASLAM_VERSION"
    git -C "$SRC" checkout --quiet --detach "$STRATASLAM_VERSION"
  fi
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
# The simulator is part of StrataSLAM, so a recording belongs to the version that
# exported it, written down next to it
STAMP="$DATA/exported_with.txt"
if [ -d "$DATA/bag" ] && [ "$(cat "$STAMP" 2>/dev/null)" = "$STRATASLAM_VERSION $SCENARIO" ]; then
  echo "already there ($STRATASLAM_VERSION $SCENARIO)"
else
  # Exported apart: the recording there was, if any, is replaced only when the
  # new one is complete, and an export cut short is not taken for a good one
  NEW="$DATA/.new"
  rm -rf "$NEW"
  mkdir -p "$DATA"
  ros2 run strataslam_ros strataslam_sim_export_bag "$SCENARIO" "$NEW" \
    --profile 19_vision_ros2/slam_demo/profiles/record.yaml
  rm -f "$STAMP"
  for file in "$NEW"/*; do
    rm -rf "$DATA/$(basename "$file")"
    mv "$file" "$DATA/"
  done
  rmdir "$NEW"
  echo "$STRATASLAM_VERSION $SCENARIO" > "$STAMP"
fi

echo
echo "Ready. In every new terminal, from $ROOT:"
echo "  source install/setup.bash"
echo "  ros2 launch slam_demo slam_demo.launch.py odometry:=wheels rate:=4"
