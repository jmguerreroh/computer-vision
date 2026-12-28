#!/usr/bin/env python3
"""Generate loan_form.png and loan_form_photo.jpg for 13_05_ransac_matching.

loan_form.png is a blank, made-up equipment loan form. loan_form_photo.jpg
SIMULATES a photograph of that same form once filled in: perspective, a
wooden desk behind it, uneven light, a soft shadow, blur, sensor noise and
JPEG compression. No camera was involved and no data in it is real.

It writes them to data/ and only needs OpenCV and NumPy. The random
generator has a fixed seed, so every run draws the same images.
"""

import os

import cv2
import numpy as np

# The images live in data/, wherever this is run from
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'data'))

W, H = 1000, 1300              # the form
PHOTO_W, PHOTO_H = 1000, 1333  # the simulated photograph
INK = (40, 40, 40)
PEN = (150, 60, 20)
FONT = cv2.FONT_HERSHEY_SIMPLEX
BOLD = cv2.FONT_HERSHEY_DUPLEX
HAND = cv2.FONT_HERSHEY_SCRIPT_SIMPLEX

# label, x, y, width of the box, what the filled copy says
FIELDS = [
    ("Loan number", 60, 235, 260, "0042"),
    ("Date", 350, 235, 260, "12 / 03"),
    ("Return before", 640, 235, 300, "26 / 03"),
    ("Course", 60, 335, 550, "Computer vision"),
    ("Group", 640, 335, 300, "B - 2"),
    ("Project", 60, 435, 880, "Following a line with a camera"),
]
ITEMS = [
    ("Depth camera", "1"), ("USB cable, 2 m", "2"), ("Tripod", "1"),
    ("Mobile robot base", "1"), ("Battery pack", "3"), ("Calibration board", "1"),
    ("Laser scanner", ""), ("Wireless gamepad", "1"),
]


def text(img, string, x, y, scale=0.6, color=INK, thickness=1, font=FONT):
    cv2.putText(img, string, (x, y), font, scale, color, thickness, cv2.LINE_AA)


def draw_form(filled):
    img = np.full((H, W, 3), 255, dtype=np.uint8)
    cv2.rectangle(img, (30, 30), (W - 30, H - 30), INK, 2)

    # Header, with a small camera drawn as the logo
    cv2.rectangle(img, (60, 65), (170, 145), INK, 3)
    cv2.rectangle(img, (90, 50), (135, 65), INK, -1)
    cv2.circle(img, (115, 105), 27, INK, 3)
    cv2.circle(img, (115, 105), 11, INK, -1)
    text(img, "ROBOTICS LABORATORY", 200, 95, 1.15, thickness=2, font=BOLD)
    text(img, "Equipment loan form", 200, 138, 0.9)
    text(img, "Form RL-07", 790, 138, 0.65)
    cv2.line(img, (30, 175), (W - 30, 175), INK, 2)

    for label, x, y, width, value in FIELDS:
        text(img, label, x, y - 10, 0.55)
        cv2.rectangle(img, (x, y), (x + width, y + 48), INK, 1)
        if filled:
            text(img, value, x + 14, y + 35, 1.0, PEN, 2, HAND)

    # Table of items
    top, row = 560, 46
    columns = [60, 130, 560, 680, 810, 940]
    text(img, "EQUIPMENT", 60, top - 18, 0.75, thickness=2, font=BOLD)
    cv2.rectangle(img, (60, top), (940, top + row), (215, 215, 215), -1)
    for i in range(len(ITEMS) + 2):
        cv2.line(img, (60, top + i * row), (940, top + i * row), INK, 1)
    for x in columns:
        cv2.line(img, (x, top), (x, top + (len(ITEMS) + 1) * row), INK, 1)
    for x, label in zip(columns, ["No.", "Description", "Units", "Checked", "Returned"]):
        text(img, label, x + 12, top + 31, 0.6, thickness=2)
    for i, (item, units) in enumerate(ITEMS):
        y = top + (i + 1) * row
        text(img, str(i + 1), 85, y + 31)
        text(img, item, 145, y + 31)
        for x in (735, 865):
            cv2.rectangle(img, (x, y + 12), (x + 22, y + 34), INK, 1)
        if filled and units:
            text(img, units, 610, y + 34, 0.95, PEN, 2, HAND)
            cv2.polylines(img, [np.array([[737, y + 22], [745, y + 32], [764, y + 6]])],
                          False, PEN, 3, cv2.LINE_AA)

    # Conditions and signatures
    text(img, "CONDITIONS", 60, 1025, 0.75, thickness=2, font=BOLD)
    for i, line in enumerate([
            "1. The equipment is returned clean, complete and with its batteries charged.",
            "2. Any fault is reported on the day it is found, before using it again.",
            "3. The equipment does not leave the building without written permission."]):
        text(img, line, 60, 1058 + 28 * i, 0.55)
    for x, label in ((60, "Signature of the borrower"), (520, "Signature of the laboratory")):
        cv2.rectangle(img, (x, 1140), (x + 420, 1230), INK, 1)
        text(img, label, x + 10, 1252, 0.5)
        if filled:
            t = np.linspace(0, 1, 120)
            sx = x + 70 + 260 * t
            sy = 1185 + 26 * np.sin(2 * np.pi * (3 + x / 260) * t) * (1 - 0.6 * t)
            cv2.polylines(img, [np.stack([sx, sy], 1).astype(np.int32)], False, PEN, 3,
                          cv2.LINE_AA)
    return img


def wooden_desk(rng):
    """Vertical planks, whose grain is noise stretched along y"""
    grain = rng.normal(0, 1, (PHOTO_H // 40 + 2, PHOTO_W)).astype(np.float32)
    grain = cv2.resize(grain, (PHOTO_W, PHOTO_H), interpolation=cv2.INTER_CUBIC)
    grain = cv2.GaussianBlur(grain, (0, 0), 1.2)
    desk = np.array([62, 98, 140], np.float32) + 11 * grain[..., None]
    desk[:, ::250] *= 0.55
    return desk


def photograph(form, rng):
    # Where the corners of the sheet fall in the photograph
    sheet = np.float32([[0, 0], [W, 0], [W, H], [0, H]])
    corners = np.float32([[112, 292], [806, 176], [908, 1118], [96, 1196]])
    H_photo = cv2.getPerspectiveTransform(sheet, corners)
    size = (PHOTO_W, PHOTO_H)
    page = cv2.warpPerspective(form, H_photo, size, flags=cv2.INTER_AREA).astype(np.float32)
    mask = cv2.warpPerspective(np.full((H, W), 255, np.uint8), H_photo, size) / 255.0

    # The sheet casts a soft shadow on the desk
    shadow = cv2.GaussianBlur(np.roll(mask, (14, 12), axis=(0, 1)), (0, 0), 14)
    desk = wooden_desk(rng) * (1 - 0.5 * shadow[..., None])
    photo = desk * (1 - mask[..., None]) + page * mask[..., None]

    # Warm light from the upper left, and the shadow of whoever takes the photo
    y, x = np.mgrid[0:PHOTO_H, 0:PHOTO_W].astype(np.float32)
    light = 1.0 - 0.32 * (0.6 * x / PHOTO_W + 0.4 * y / PHOTO_H)
    edge = 1 / (1 + np.exp(-(x + 0.55 * y - 1330) / 45))
    photo *= (light * (1 - 0.22 * edge))[..., None] * np.float32([0.90, 0.96, 1.0])

    photo = cv2.GaussianBlur(photo, (0, 0), 0.8)
    photo += rng.normal(0, 4.0, photo.shape)
    return np.clip(photo, 0, 255).astype(np.uint8)


cv2.imwrite("loan_form.png", draw_form(filled=False))
cv2.imwrite("loan_form_photo.jpg", photograph(draw_form(filled=True), np.random.default_rng(7)),
            [cv2.IMWRITE_JPEG_QUALITY, 90])
print(f"Created loan_form.png ({W}x{H}) and loan_form_photo.jpg ({PHOTO_W}x{PHOTO_H})")
