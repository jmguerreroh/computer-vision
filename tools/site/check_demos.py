#!/usr/bin/env python3
"""
Checks that the demos of the website give what the C++ examples give.

It opens each demo in Chrome with the initial values and compares its result
with the window the example itself showed, captured by run_examples.py
--capture: the demo's canvas is reduced as the example's showFit() does and
both are compared pixel by pixel. Where the example prints a number, the demo
must show the same one.

  python3 tools/site/build_site.py --captures DIR
  python3 -m http.server -d tools/site/_build/site 8931 &
  python3 tools/site/check_demos.py --captures DIR [--url http://127.0.0.1:8931/]

Needs playwright and Chrome. Exit code 0 if every demo matches.
"""

import argparse
import base64
import concurrent.futures
import glob
import os
import re
import sys
import tempfile
import urllib.request

import cv2
import numpy as np

PAGES = {'02': '02_image_formation', '04': '04_pixel_and_filtering', '05': '05_histogram',
         '07': '07_geometric_and_registration', '08': '08_edge_detection', '09': '09_model_fitting',
         '10': '10_region_segmentation', '11': '11_morphological_operations',
         '12': '12_region_descriptors', '13': '13_keypoints'}

# (example, demo, {control: value} on top of the initial ones, window of the
# example or None, regular expression of its output, a value of the book for
# the numbers the example only writes on its image, or None). The number the
# expression captures must appear in the status line of the demo.
CASES = [
    ('02_01', 'lens', {}, None, r'image distance v +([\d.]+)'),
    ('02_01', 'lens', {}, None, r'photographic.*near ([\d.]+)'),
    ('02_01', 'lens', {}, None, r'one pixel.*far +([\d.]+)'),
    ('04_01', 'points', {}, 'Inverse (Negative)', None),
    ('04_01', 'points', {'op': 1}, 'Binary Threshold', None),
    ('04_04', 'gamma', {}, 'Gamma 0.45 (brighter)', None),
    ('04_04', 'gamma', {'g': 2.2}, 'Gamma 2.2 (darker)', None),
    ('04_04', 'gamma', {'curve': 1}, 'Logarithmic', None),
    ('04_04', 'gamma', {'curve': 2}, 'Negative', None),
    ('04_05', 'smoothing', {}, 'Median 5x5 on noisy (noise removed)', None),
    ('04_05', 'smoothing', {'filter': 0}, 'Gaussian 5x5 on noisy (smudges remain)', None),
    ('05_01', 'equalization', {}, 'Equalized Image', None),
    ('05_01', 'equalization', {'mode': 1}, 'Equalized V channel only (colors preserved)', None),
    ('05_01', 'equalization', {'mode': 2}, 'CLAHE on V channel (local, contrast limited)', None),
    ('07_02', 'affine', {}, 'Rotation', None),
    ('07_02', 'affine', {'angle': 0, 'scale': 1, 'tx': 100, 'ty': 100}, 'Translation', None),
    ('07_03', 'perspective', {}, 'Perspective corrected (4 points)', None),
    ('08_01', 'sobel', {}, 'Sobel: Combined Edges (horizontal + vertical)', None),
    ('08_01', 'sobel', {'dir': 0}, 'Sobel: Gradient X (vertical edges)', None),
    ('08_01', 'sobel', {'dir': 1}, 'Sobel: Gradient Y (horizontal edges)', None),
    ('08_01', 'sobel', {'dir': 3}, 'Sobel: Mixed derivative d2/dxdy (corners and slanted edges)', None),
    ('08_02', 'canny', {}, '3. Canny Edges (Direct)', None),
    ('08_02', 'canny', {'blur': 1}, '5. Canny Edges (After Blur)', None),
    ('08_03', 'laplacian', {}, 'Manual: Laplacian 4-connected', None),
    ('08_03', 'laplacian', {'mask': 1}, 'Manual: Laplacian 8-connected', None),
    ('08_03', 'laplacian', {'mask': 2}, 'OpenCV: Laplacian (ksize=1)', None),
    ('08_04', 'contours', {}, 'Contours Only', r'Total contours found: (\d+)'),
    ('09_01', 'lines', {}, '4. Standard Hough Lines', r'Standard Hough: (\d+)'),
    ('09_01', 'lines', {'kind': 1}, '5. Probabilistic Hough Lines', r'Probabilistic Hough: (\d+)'),
    ('09_02', 'circles', {}, None, r'Circles found: (\d+)'),
    ('10_01', 'threshold', {'method': 5}, None, '171'),
    ('10_01', 'threshold', {'method': 6}, None, '218'),
    ('10_02', 'components', {}, None, r'Otsu threshold value: (\d+)'),
    ('10_02', 'components', {}, None, r'Valid components[^:]*: (\d+)'),
    ('10_04', 'color', {}, None, r'Orange:.*-> ([\d.]+)%'),
    ('10_04', 'color', {'from': 58, 'to': 82}, None, r'Green:.*-> ([\d.]+)%'),
    ('10_04', 'color', {'from': 100, 'to': 130}, None, r'Blue:.*-> ([\d.]+)%'),
    ('11_01', 'morphology', {}, 'Erode and Dilate Demo', None),
    ('11_06', 'compound', {}, 'Compound Morphological Operations Demo', None),
    ('11_02', 'outline', {}, 'Morphological Contours Demo', None),
    ('11_07', 'illumination', {'op': 0}, None, r'threshold (\d+), marks'),
    ('11_07', 'illumination', {'op': 0}, None, r'marks ([\d.]+)%'),
    ('12_01', 'hull', {}, None, r'solidity +([\d.]+)'),
    ('12_01', 'hull', {}, None, r'(\d+) defect\(s\) kept'),
    ('13_01', 'harris', {}, 'Detected Corners (on Original)', None),
    ('13_02', 'shitomasi', {}, None, r'Detected (\d+) corners'),
    ('13_04', 'orb', {}, None, r'Features: (\d+)(?![\s\S]*Features: )'),
]

SET = """(root, values) => {
  const ids = Object.keys(values);
  for (const id of ids) {
    const e = root.querySelector(`[data-id="${id}"]`);
    e.value = values[id];
    e.dispatchEvent(new Event('input', { bubbles: true }));
  }
}"""


def fit(image):
    side = max(image.shape[:2])
    f = 800 / side
    return image if side <= 800 else cv2.resize(image, None, fx=f, fy=f, interpolation=cv2.INTER_AREA)


def check_page(chapter, args):
    from playwright.sync_api import sync_playwright
    lines, bad = [], 0
    with sync_playwright() as p:
        browser = p.chromium.launch(channel='chrome')
        page = browser.new_page(viewport={'width': 1300, 'height': 1000})
        page.route(args.opencv_url, lambda route: route.fulfill(
            path=args.opencv, content_type='application/javascript',
            headers={'Access-Control-Allow-Origin': '*'}))
        page.goto(f'{args.url}{PAGES[chapter]}/')
        started = set()
        for example, demo, values, window, pattern in CASES:
            if example[:2] != chapter:
                continue
            root = page.locator(f'[data-demo={demo}]')
            root.scroll_into_view_if_needed()
            if demo != 'lens' and demo not in started:
                root.locator('.cv-start').click()
                root.locator('.cv-stage canvas').wait_for(state='visible', timeout=60000)
                started.add(demo)
            root.locator('.cv-reset').click()
            root.evaluate(SET, values)
            page.wait_for_timeout(150)
            page.wait_for_function('() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(() => r(true))))')
            folder = sorted(glob.glob(os.path.join(args.captures, example + '_*')))[0]
            what, ok = '', True
            if window:
                titles = dict(reversed(l.split('\t', 1)) for l in
                              open(os.path.join(folder, 'windows.tsv')).read().splitlines())
                want = cv2.imread(os.path.join(folder, titles[window] + '.png'))
                data = root.locator('.cv-stage canvas').evaluate("(c) => c.toDataURL('image/png')")
                got = cv2.imdecode(np.frombuffer(base64.b64decode(data.split(',')[1]), np.uint8), 1)
                got = fit(got)
                if got.shape != want.shape:
                    ok, what = False, f'size {got.shape} against {want.shape}'
                else:
                    off = np.abs(got.astype(int) - want).max(axis=2)
                    if demo == 'harris':
                        off = off[40:]       # the example writes a caption there
                    # The browser has OpenCV 4.10 and Ubuntu 24.04 has 4.6, which
                    # covers a few pixels less along thick lines: up to 0.1 %
                    ok = (off > 2).mean() < 1e-3
                    what = f'{100 * (off > 2).mean():.3f} % of the pixels differ (largest {off.max()})'
            if pattern:
                output = open(os.path.join(folder, 'output.txt')).read()
                found = re.search(pattern, output)
                number = pattern if pattern.isdigit() else found.group(1) if found else 'nothing'
                text = root.inner_text().replace(',', '.') if demo == 'lens' else \
                    root.locator('.cv-status').inner_text().replace(',', '.')
                shown = [float(x) for x in re.findall(r'\d+(?:\.\d+)?', text)]
                # The demo may show fewer decimals than the example
                same = number != 'nothing' and any(
                    abs(float(x) - float(number)) <= (0.5 * 10 ** -len(x.partition('.')[2]) + 1e-9
                                                     if '.' in x else 0)
                    for x in re.findall(r'\d+(?:\.\d+)?', text))
                ok, what = ok and same, (what + ' · ' if what else '') + f'example {number}, demo "{text if demo != "lens" else shown}"'
            bad += not ok
            lines.append(f'  [{"ok  " if ok else "FAIL"}] {example} {demo} {values or ""}: {what}')
        browser.close()
    return lines, bad


def main():
    parser = argparse.ArgumentParser(description=__doc__.split('\n\n')[0].strip())
    parser.add_argument('--captures', required=True)
    parser.add_argument('--url', default='http://127.0.0.1:8931/')
    args = parser.parse_args()
    # OpenCV for the browser is 10 MB: downloaded once, not once per chapter
    script = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'theme', 'demos.js')).read()
    args.opencv_url = re.search(r"const OPENCV = '([^']+)'", script).group(1)
    folder = tempfile.TemporaryDirectory()
    args.opencv = os.path.join(folder.name, 'opencv.js')
    urllib.request.urlretrieve(args.opencv_url, args.opencv)
    bad = 0
    with concurrent.futures.ProcessPoolExecutor(4) as pool:
        for lines, n in pool.map(check_page, PAGES, [args] * len(PAGES)):
            print('\n'.join(lines), flush=True)
            bad += n
    print(f'{len(CASES)} comparisons, {bad} different')
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
