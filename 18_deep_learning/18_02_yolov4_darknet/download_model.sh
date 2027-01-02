#!/bin/bash
# Download YOLOv4-tiny model files for OpenCV DNN
# Author: José Miguel Guerrero Hernández
#
# This script runs in every build, so it must never break the build: with
# no network it warns and exits 0, like the download scripts of 18_03 and 18_04.
#
# It also refuses to leave a half-written file behind. `wget -O` creates the
# destination before it knows whether the transfer will work, so a failed
# download used to leave a 0-byte file that the next run reported as "already
# exists, skipping". That file was never repaired, not even once the network
# came back.
#
# Each file comes from a fixed version and its SHA-256 is checked, so that what
# arrives is the model this example was tested with.

set -e

CFG_DIR="../../data/models/yolov4"
mkdir -p "$CFG_DIR"

MISSING=""

# wget if it is there, curl otherwise: a fresh Ubuntu ships neither, and saying
# only "could not download" hid the real reason, which was the missing tool.
if command -v wget > /dev/null 2>&1; then
  fetch() { wget -q --show-progress -O "$1" "$2"; }
elif command -v curl > /dev/null 2>&1; then
  fetch() { curl -fL --progress-bar -o "$1" "$2"; }
else
  echo "WARNING: neither wget nor curl is installed, so the YOLOv4-tiny model"
  echo "cannot be downloaded. Install one (sudo apt install wget) and re-run"
  echo "'bash download_model.sh' in this folder. The build continues."
  exit 0
fi

# Fetch a file only if it is not already there AND complete, and check that it is
# the expected one. Returns non-zero on failure, after removing whatever the
# download left, so the next run retries.
download() {
  local target="$1" url="$2" min_size="$3" description="$4" sha256="$5"

  if [ -s "$target" ]; then
    local bytes
    bytes=$(stat -c%s "$target")
    if [ "$bytes" -ge "$min_size" ]; then
      echo "$(basename "$target") already exists, skipping."
      return 0
    fi
    echo "$(basename "$target") is only $bytes bytes, too small: downloading again."
    rm -f "$target"
  fi

  echo "Downloading $(basename "$target") ($description)..."
  if fetch "$target" "$url"; then
    if echo "$sha256  $target" | sha256sum --check --status; then
      return 0
    fi
    echo "WARNING: $(basename "$target") is not the expected file (its SHA-256 differs)."
  else
    echo "WARNING: could not download $(basename "$target")."
  fi
  rm -f "$target"          # never leave a half-downloaded file
  return 1
}

echo "=== Downloading YOLOv4-tiny model ==="

BASE_RAW="https://raw.githubusercontent.com/AlexeyAB/darknet/59596d7880f6504768df41d6daa586f5cb2b932f"
BASE_REL="https://github.com/AlexeyAB/darknet/releases/download/darknet_yolo_v4_pre"

SHA_CFG="f858e3724962eedf3ac44e3b6cb3f0c3d9ed067c306bb831f539c578b924c90e"
SHA_WEIGHTS="cf9fbfd0f6d4869b35762f56100f50ed05268084078805f0e7989efe5bb8ca87"
SHA_NAMES="634a1132eb33f8091d60f2c346ababe8b905ae08387037aed883953b7329af84"

download "$CFG_DIR/yolov4-tiny.cfg"     "$BASE_RAW/cfg/yolov4-tiny.cfg"  1000     "~3 KB"  "$SHA_CFG"     || MISSING="$MISSING yolov4-tiny.cfg"
download "$CFG_DIR/yolov4-tiny.weights" "$BASE_REL/yolov4-tiny.weights"  20000000 "~24 MB" "$SHA_WEIGHTS" || MISSING="$MISSING yolov4-tiny.weights"
download "$CFG_DIR/coco.names"          "$BASE_RAW/data/coco.names"      500      "~1 KB"  "$SHA_NAMES"   || MISSING="$MISSING coco.names"

if [ -n "$MISSING" ]; then
  echo ""
  echo "Skipping the YOLOv4-tiny download - still missing:$MISSING"
  echo "The build continues; 18_02_yolov4_darknet will report the missing model"
  echo "when you run it. Re-run 'bash download_model.sh' in this folder once you"
  echo "have network access."
  exit 0
fi

echo ""
echo "=== Done! ==="
echo "Files in $CFG_DIR/:"
ls -lh "$CFG_DIR/"
