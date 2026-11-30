#!/bin/bash
# Download the TUM RGB-D sequence freiburg1_desk for 15_14_visual_odometry
# Author: José Miguel Guerrero Hernández
#
# TUM RGB-D benchmark (Sturm, Engelhard, Endres, Burgard and Cremers, "A
# Benchmark for the Evaluation of RGB-D SLAM Systems", IROS 2012). The data is
# licensed under CC BY 4.0: https://cvg.cit.tum.de/data/datasets/rgbd-dataset
#
# About 344 MB to download and 353 MB once extracted, so it is not part of the
# repository and the build does not fetch it: run this script once by hand.
# A failed transfer leaves nothing behind, so running it again retries.

set -e

DATA_DIR="../../data/tum_rgbd"
NAME="rgbd_dataset_freiburg1_desk"
URL="https://cvg.cit.tum.de/rgbd/dataset/freiburg1/$NAME.tgz"

mkdir -p "$DATA_DIR"
if [ -f "$DATA_DIR/$NAME/groundtruth.txt" ] && [ -f "$DATA_DIR/$NAME/rgb.txt" ]; then
  echo "$NAME already exists, skipping."
  exit 0
fi

if command -v wget > /dev/null 2>&1; then
  transfer() { wget -q --show-progress -O "$1" "$2"; }
elif command -v curl > /dev/null 2>&1; then
  transfer() { curl -fL --progress-bar -o "$1" "$2"; }
else
  echo "Error: neither wget nor curl is installed (sudo apt install wget)."
  exit 1
fi

ARCHIVE="$DATA_DIR/$NAME.tgz"
echo "=== Downloading $NAME (~344 MB) ==="
if ! transfer "$ARCHIVE" "$URL"; then
  rm -f "$ARCHIVE"
  echo "Error: could not download $URL"
  exit 1
fi
echo "Extracting..."
if ! tar xzf "$ARCHIVE" -C "$DATA_DIR"; then
  rm -rf "$ARCHIVE" "${DATA_DIR:?}/$NAME"
  echo "Error: the archive is damaged; run the script again."
  exit 1
fi
rm -f "$ARCHIVE"
echo "=== Done! ==="
du -sh "$DATA_DIR/$NAME"
