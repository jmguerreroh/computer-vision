#!/usr/bin/env python3
"""
Plays the user of the examples written in Python, as autopilot.cpp does with
the C++ ones.

LD_PRELOAD does not work here: the cv2 module of pip carries OpenCV inside, and
its calls never go through the dynamic linker. So this script replaces the
functions of cv2 that wait for a person, and then runs the example:

  python3 tools/ci/autopilot.py path/to/main.py [arguments of the example]

The user does the same as in autopilot.cpp, with the same variables:

  - waitKey(0) answers ESC at once, and a timed waitKey after AUTOPILOT_FRAMES
    calls (30 by default). The windows are really drawn.
  - AUTOPILOT_SCRIPT is a list of clicks ("120,80") and keys ("r"), one per
    waitKey, to do before leaving.
  - With AUTOPILOT_CAPTURE_DIR set, every window is saved in NN.png, in order of
    appearance, with the titles in windows.tsv.
"""

import atexit
import os
import runpy
import sys

import cv2

ESC = 27
FRAMES = int(os.environ.get('AUTOPILOT_FRAMES', 30))
CAPTURE_DIR = os.environ.get('AUTOPILOT_CAPTURE_DIR', '')

real_show, real_wait, real_set = cv2.imshow, cv2.waitKey, cv2.setMouseCallback
script = os.environ.get('AUTOPILOT_SCRIPT', '').split()
windows = {}         # title -> last image shown
mouse = {'callback': None, 'data': None}
timed = 0


def imshow(title, image):
    real_show(title, image)
    windows[title] = image.copy()


def set_mouse_callback(title, callback, data=None):
    real_set(title, callback, data)
    mouse.update(callback=callback, data=data)


def wait_key(delay=0):
    global timed
    real_wait(1)
    if script:
        step = script.pop(0)
        if ',' not in step:
            return ord(step[0])
        if mouse['callback']:
            x, y = map(int, step.split(','))
            mouse['callback'](cv2.EVENT_LBUTTONDOWN, x, y, cv2.EVENT_FLAG_LBUTTON, mouse['data'])
            mouse['callback'](cv2.EVENT_LBUTTONUP, x, y, 0, mouse['data'])
        return -1
    if delay > 0:
        timed += 1
        if timed <= FRAMES:
            return -1
    return ESC


def save():
    with open(os.path.join(CAPTURE_DIR, 'windows.tsv'), 'w', encoding='utf-8') as names:
        for number, (title, image) in enumerate(windows.items(), 1):
            cv2.imwrite(os.path.join(CAPTURE_DIR, '%02d.png' % number), image)
            names.write('%02d\t%s\n' % (number, title))


if __name__ == '__main__':
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    cv2.imshow, cv2.waitKey, cv2.setMouseCallback = imshow, wait_key, set_mouse_callback
    if CAPTURE_DIR:
        atexit.register(save)
    sys.argv = sys.argv[1:]
    sys.path[0] = os.path.dirname(os.path.realpath(sys.argv[0]))
    runpy.run_path(sys.argv[0], run_name='__main__')
