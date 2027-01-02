#!/bin/bash
# Download the weights of MobileSAM, the segmentation model of this example
# Author: José Miguel Guerrero Hernández
#
# This script runs as part of the build, so it must never break it: with no
# network it warns and exits 0, like the download scripts of 18_02 to 18_04. A
# failed transfer never leaves a half-written file behind, so the next run
# retries instead of trusting it.
#
# The weights of MobileSAM are Apache-2.0 (https://github.com/ChaoningZhang/MobileSAM).
# This is the copy that ultralytics publishes. The ultralytics package, which the
# example needs to run them, is AGPL-3.0: pip install ultralytics

set -e

MODEL_DIR="../../data/models/mobile_sam"
MODEL="$MODEL_DIR/mobile_sam.pt"
URL="https://github.com/ultralytics/assets/releases/download/v8.3.0/mobile_sam.pt"
SHA256="6dbb90523a35330fedd7f1d3dfc66f995213d81b29a5ca8108dbcdd4e37d6c2f"
MIN_BYTES=40000000

mkdir -p "$MODEL_DIR"

if [ -s "$MODEL" ] && [ "$(stat -c%s "$MODEL")" -ge "$MIN_BYTES" ]; then
  echo "mobile_sam.pt already exists, skipping."
  exit 0
fi
rm -f "$MODEL"

if command -v wget > /dev/null 2>&1; then
  transfer() { wget -q --show-progress -O "$1" "$2"; }
elif command -v curl > /dev/null 2>&1; then
  transfer() { curl -fL --progress-bar -o "$1" "$2"; }
else
  echo "WARNING: neither wget nor curl is installed, so the MobileSAM weights cannot"
  echo "be downloaded. Install one (sudo apt install wget) and re-run"
  echo "'bash download_model.sh' in this folder. The build continues."
  exit 0
fi

echo "=== Downloading MobileSAM (~40 MB) ==="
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
echo "WARNING: could not download mobile_sam.pt. The build continues;"
echo "18_05_promptable_segmentation will report the missing model when you run it."
echo "Re-run 'bash download_model.sh' in this folder once you have network access."
exit 0
