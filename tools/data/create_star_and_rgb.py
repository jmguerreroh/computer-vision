#!/usr/bin/env python3
"""Generate star.png and rgb_circles.png, two synthetic test images.

star.png: a white five-pointed star on black, slightly rotated so that none of
its edges is aligned with the pixel grid (11_05_skeletonization).

rgb_circles.png: three overlapping disks of pure red, green and blue, added as lights,
on a white background (03_02_color_spaces).

It writes them to data/ and only needs OpenCV and NumPy.
"""

import os

import cv2
import numpy as np

# The images live in data/, wherever this is run from
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'data'))


def star(width=800, height=600, outer=260, inner=104, tilt_deg=-4):
    img = np.zeros((height, width), dtype=np.uint8)
    center = np.array([width / 2, height / 2 + 15])
    vertices = []
    for k in range(10):
        radius = outer if k % 2 == 0 else inner
        angle = np.radians(-90 + tilt_deg + 36 * k)
        vertices.append(center + radius * np.array([np.cos(angle), np.sin(angle)]))
    cv2.fillPoly(img, [np.round(vertices).astype(np.int32)], 255)
    return img


def rgb_disks(size=640, radius=190, offset=112):
    light = np.zeros((size, size, 3), dtype=np.uint8)
    center = np.array([size / 2, size / 2 + 25])
    # BGR channel, direction of the disk and color of its letter
    disks = [(2, -90, "R", (0, 0, 0)), (1, 150, "G", (0, 0, 0)), (0, 30, "B", (255, 255, 255))]
    painted = np.zeros((size, size), dtype=np.uint8)
    letters = []
    for channel, angle_deg, letter, color in disks:
        angle = np.radians(angle_deg)
        direction = np.array([np.cos(angle), np.sin(angle)])
        x, y = np.round(center + offset * direction).astype(int).tolist()
        disk = np.zeros((size, size), dtype=np.uint8)
        cv2.circle(disk, (x, y), radius, 255, -1)
        light[..., channel] = disk
        painted |= disk
        letters.append((letter, center + 1.75 * offset * direction, color))
    light[painted == 0] = 255
    for letter, position, color in letters:
        (w, h), _ = cv2.getTextSize(letter, cv2.FONT_HERSHEY_SIMPLEX, 3, 10)
        origin = (int(position[0] - w / 2), int(position[1] + h / 2))
        cv2.putText(light, letter, origin, cv2.FONT_HERSHEY_SIMPLEX, 3, color, 10)
    return light


cv2.imwrite("star.png", star())
cv2.imwrite("rgb_circles.png", rgb_disks())
print("Created star.png and rgb_circles.png")
