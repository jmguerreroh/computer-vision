#!/usr/bin/env python3
"""
Segment whatever is under a click with MobileSAM, a promptable model.

A click does not say which object it means: on a football player it can be the
shirt, the whole kit or the person inside it. That is why the model answers with
three masks, from the part to the whole, each with a score.

Requirements:
    pip install ultralytics
    bash download_model.sh      # once: the weights, 40 MB

Usage:
    python3 main.py                                     # the two clicks of the book
    python3 main.py ../../data/coins.png --point 300,300
    python3 main.py --point 600,250 --point 1116,1205

Then click anywhere on the photo. Press q or ESC to quit.

It is written in Python because of the decoder. With MobileSAM exported to ONNX,
cv::dnn reads the image encoder in OpenCV 4.8.1 and 4.10, but not the part that
turns a click into masks: it stops at operations such as Expand or Slice. OpenCV
4.6 reads neither of the two.

Licenses: the weights of MobileSAM are Apache-2.0. The ultralytics package,
which runs them, is AGPL-3.0.

Author: José Miguel Guerrero Hernández
"""

import argparse
import os
import sys
import time

# realpath: the build leaves a link to this file in vision_examples/bin/
HERE = os.path.dirname(os.path.realpath(__file__))
IMAGE = "../../data/football_player.png"
MODEL = "../../data/models/mobile_sam/mobile_sam.pt"
BOOK_CLICKS = [(1116, 1205), (690, 700)]   # the ball and the back of the player

MAX_PHOTO_SIDE = 800        # the photo to click on, in screen pixels
PANEL_SIDE = 600            # each of the three masks
MASK_COLOR = (160, 40, 255)      # BGR
CLICK_COLOR = (255, 230, 0)
PHOTO_WINDOW = "Click on an object (q to quit)"
CLICK_WINDOW = "Masks of the last click"
ESC = 27


def click(text):
    """Reads a "x,y" argument."""
    x, y = text.split(",")       # argparse reports the ValueError as a bad value
    return int(x), int(y)


def parse_arguments():
    parser = argparse.ArgumentParser(
        description="Segment what is under a click with MobileSAM: three masks per click")
    parser.add_argument("image", nargs="?", default=os.path.normpath(os.path.join(HERE, IMAGE)),
                        help="input file (default: data/football_player.png)")
    parser.add_argument("--point", type=click, action="append", metavar="X,Y",
                        help="a click, in pixels of the image; it can be repeated "
                             "(default: the two of the book, 1116,1205 and 690,700)")
    parser.add_argument("--model", default=os.path.normpath(os.path.join(HERE, MODEL)),
                        help="weights of MobileSAM (default: data/models/mobile_sam/mobile_sam.pt)")
    return parser.parse_args()


args = parse_arguments()   # before the imports: --help works without the package

if not os.path.isfile(args.model):
    sys.exit("Error: the model %s does not exist.\n"
             "Download it once with 'bash download_model.sh' in the folder of this example "
             "(18_deep_learning/18_05_promptable_segmentation)." % args.model)
try:
    import cv2
    import numpy as np
    from ultralytics import SAM
except ImportError as error:
    sys.exit("Error: %s.\nInstall what this example needs with:\n"
             "    pip install ultralytics" % error)


class Segmenter:
    """MobileSAM with a photo loaded, ready to answer clicks."""

    def __init__(self, model_path, image):
        sam = SAM(model_path)

        # ultralytics returns one mask per click, and predict() has no option to
        # change it. The inference() of its predictor does, but the predictor does
        # not exist until the first call: this one creates it, and nothing else
        # is wanted from it
        sam.predict(image, points=[[0, 0]], labels=[1], conf=0.0, device="cpu", verbose=False)
        self.predictor = sam.predictor
        inference = self.predictor.inference

        def three_masks(im, *positional, **named):
            return inference(im, *positional, **{**named, "multimask_output": True})

        self.predictor.inference = three_masks

        # The model has two parts. The encoder looks at the whole photo: it is the
        # slow one, but it does not depend on the click, so it runs only once
        start = time.perf_counter()
        self.predictor.set_image(image)
        self.encoder_ms = 1000 * (time.perf_counter() - start)

    def masks_at(self, point):
        """Returns [(mask, score)], from the smallest mask to the largest one."""
        # Label 1 says "this belongs to the object"; a 0 would say "this does not"
        result = self.predictor(points=[list(point)], labels=[1])[0]
        if result.masks is None:
            return []
        masks = result.masks.data.cpu().numpy().astype(bool)
        scores = result.boxes.conf.cpu().numpy()
        return sorted(zip(masks, scores), key=lambda pair: pair[0].sum())


def reduce(image, side):
    """Copy for the screen, with the long side reduced to fit, and its scale."""
    factor = min(1.0, side / max(image.shape[:2]))
    return cv2.resize(image, None, fx=factor, fy=factor, interpolation=cv2.INTER_AREA), factor


def draw(image, point, masks):
    """One panel per mask, side by side: the mask tinted, its outline and the click."""
    panels = []
    for mask, score in masks:
        tinted = cv2.addWeighted(image, 0.45, np.full_like(image, MASK_COLOR), 0.55, 0)
        view = np.where(mask[..., np.newaxis], tinted, image)
        panel, factor = reduce(view, PANEL_SIDE)

        # Lines and text go on the reduced panel, so they keep their thickness
        small, _ = reduce(mask.astype(np.uint8) * 255, PANEL_SIDE)
        outline, _ = cv2.findContours((small > 127).astype(np.uint8), cv2.RETR_LIST,
                                      cv2.CHAIN_APPROX_NONE)
        cv2.drawContours(panel, outline, -1, (255, 255, 255), 1, cv2.LINE_AA)
        center = (round(point[0] * factor), round(point[1] * factor))
        cv2.drawMarker(panel, center, (0, 0, 0), cv2.MARKER_STAR, 16, 4, cv2.LINE_AA)
        cv2.drawMarker(panel, center, CLICK_COLOR, cv2.MARKER_STAR, 14, 2, cv2.LINE_AA)
        caption = "%.2f %% of the image, score %.2f" % (100 * mask.mean(), score)
        cv2.rectangle(panel, (0, 0), (panel.shape[1], 30), (60, 60, 60), cv2.FILLED)
        cv2.putText(panel, caption, (10, 21), cv2.FONT_HERSHEY_SIMPLEX, 0.6,
                    (255, 255, 255), 1, cv2.LINE_AA)
        panels.append(cv2.copyMakeBorder(panel, 0, 0, 0, 4, cv2.BORDER_CONSTANT))
    return cv2.hconcat(panels)


def answer(segmenter, image, point, window):
    """Segments one click, prints the three masks and shows them."""
    start = time.perf_counter()
    masks = segmenter.masks_at(point)
    elapsed = 1000 * (time.perf_counter() - start)
    print("Click at (%d, %d), %.0f ms:" % (point[0], point[1], elapsed))
    for number, (mask, score) in enumerate(masks, 1):
        print("  mask %d: %5.2f %% of the image, score %.2f" % (number, 100 * mask.mean(), score))
    if masks:
        cv2.imshow(window, draw(image, point, masks))


def main():
    image = cv2.imread(args.image, cv2.IMREAD_COLOR)
    if image is None:
        sys.exit("Error: could not open or find the image %s" % args.image)
    height, width = image.shape[:2]
    points = args.point or [p for p in BOOK_CLICKS if p[0] < width and p[1] < height]
    for x, y in points:
        if not (0 <= x < width and 0 <= y < height):
            sys.exit("Error: the point %d,%d is outside the image, which is %dx%d"
                     % (x, y, width, height))

    segmenter = Segmenter(args.model, image)
    print("Photo of %dx%d, encoded once in %.0f ms" % (width, height, segmenter.encoder_ms))
    for point in points:
        answer(segmenter, image, point, "Click at (%d, %d)" % point)

    # From here on, the clicks are those of the user
    photo, factor = reduce(image, MAX_PHOTO_SIDE)
    clicks = []

    def on_mouse(event, x, y, _flags, _data):
        if event == cv2.EVENT_LBUTTONDOWN:
            # From the reduced photo back to the pixels of the image
            clicks.append((min(width - 1, int(x / factor)), min(height - 1, int(y / factor))))

    cv2.imshow(PHOTO_WINDOW, photo)
    cv2.setMouseCallback(PHOTO_WINDOW, on_mouse)
    while cv2.waitKey(20) & 0xFF not in (ord("q"), ESC):
        # Closing the window of the photo also ends the example
        if cv2.getWindowProperty(PHOTO_WINDOW, cv2.WND_PROP_VISIBLE) < 1:
            break
        if clicks:
            answer(segmenter, image, clicks.pop(), CLICK_WINDOW)
            clicks.clear()
    cv2.destroyAllWindows()


if __name__ == "__main__":
    main()
