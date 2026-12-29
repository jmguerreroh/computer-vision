#!/usr/bin/env python3
"""Writes aerial_view_hazy.png, the source image of 05_03_histogram_matching.

aerial_view.png already has nearly the same tonal distribution as
building_facade.png, the reference of that example, so matching one to the
other would have little to transfer. This adds the haze the photograph does
not have: a veil of scattered light lifts the blacks and compresses the
contrast, which squeezes the histogram into a high band (levels 95 to 250).
A small dither, seeded so the file is always the same, keeps that squeeze from
leaving a comb, so that the only comb is the one the matching itself causes.
It is the image of the histogram matching figure and table of chapter 5.

Usage: python3 create_aerial_view_hazy.py
"""
import os

import cv2
import numpy as np

# The images live in data/, wherever this is run from
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'data'))

VEIL = (95, 250)

gray = cv2.imread('aerial_view.png', cv2.IMREAD_GRAYSCALE)
a, b = VEIL
veiled = a + gray.astype(np.float32) * (b - a) / 255.0
dither = np.random.default_rng(5).uniform(-0.5, 0.5, veiled.shape)
hazy = np.clip(np.rint(veiled + dither), 0, 255).astype(np.uint8)
cv2.imwrite('aerial_view_hazy.png', hazy, [cv2.IMWRITE_PNG_COMPRESSION, 9])
print('aerial_view_hazy.png: %d distinct levels' % len(np.unique(hazy)))
