#!/bin/bash
# Download the MiDaS v2.1 small depth model (ONNX) for OpenCV DNN
# Author: José Miguel Guerrero Hernández
#
# This script runs in every build, so it must never break the build: with
# no network it warns and exits 0, like the download scripts of 18_02 to 18_04.
# A failed transfer never leaves a half-written file behind, so the next run
# retries instead of trusting it.
#
# MiDaS is MIT-licensed (https://github.com/isl-org/MiDaS). The ONNX file is the
# one its authors publish with release v2_1: nothing is exported locally, so
# the file is the same on every machine.

set -e

MODEL_DIR="../../data/models/midas"
MODEL="$MODEL_DIR/model-small.onnx"
URL="https://github.com/isl-org/MiDaS/releases/download/v2_1/model-small.onnx"
SHA256="2d8c6cb8f415229daf1eb041024208e2608c9f98e17c81cc7c6ecb449c56fd58"
MIN_BYTES=60000000

mkdir -p "$MODEL_DIR"

if [ -s "$MODEL" ] && [ "$(stat -c%s "$MODEL")" -ge "$MIN_BYTES" ]; then
  echo "model-small.onnx already exists, skipping."
  exit 0
fi
rm -f "$MODEL"

if command -v wget > /dev/null 2>&1; then
  transfer() { wget -q --show-progress -O "$1" "$2"; }
elif command -v curl > /dev/null 2>&1; then
  transfer() { curl -fL --progress-bar -o "$1" "$2"; }
else
  echo "WARNING: neither wget nor curl is installed, so the MiDaS model cannot"
  echo "be downloaded. Install one (sudo apt install wget) and re-run"
  echo "'bash download_model.sh' in this folder. The build continues."
  exit 0
fi

echo "=== Downloading MiDaS v2.1 small (~66 MB) ==="
if transfer "$MODEL" "$URL"; then
  # What arrives has to be the model this example was tested with
  if echo "$SHA256  $MODEL" | sha256sum --check --status; then
    echo "=== Done! ==="
    ls -lh "$MODEL"
    exit 0
  fi
  echo "WARNING: the file downloaded is not the expected one (its SHA-256 differs)."
fi

rm -f "$MODEL"          # never leave a half-written file
echo ""
echo "WARNING: could not download model-small.onnx. The build continues;"
echo "18_06_monocular_depth will report the missing model when you run it."
echo "Re-run 'bash download_model.sh' in this folder once you have network access."
exit 0
