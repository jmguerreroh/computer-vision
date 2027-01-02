#!/usr/bin/env python3
"""
Checks that the demos of the website give what the C++ examples give.

It opens each demo in Chrome with the initial values and compares its result
with the window the example itself showed, captured by run_examples.py
--capture: the demo's canvas is reduced as the example's showFit() does and
both are compared pixel by pixel. Where the example prints a number, the demo
must show the same one.

It also searches the website in both languages, because a search that breaks
gives no error: it only says that there are no results. And it fails if a page
asks anything to another server, as the libraries and the fonts are served by the
site itself (vendor.py). Only the theme does, for the stars of the repository.

  python3 tools/site/build_site.py --captures DIR
  python3 -m http.server -d tools/site/_build/site 8931 &
  python3 tools/site/check_demos.py --captures DIR [--url http://127.0.0.1:8931/]

Needs playwright and Chrome. Exit code 0 if every demo matches and
every search finds its page.
"""

import argparse
import base64
import concurrent.futures
import glob
import os
import re
import sys

import cv2
import numpy as np

PAGES = {'02': '02_image_formation', '03': '03_digital_image_and_color',
         '04': '04_pixel_and_filtering', '05': '05_histogram', '06': '06_frequency',
         '07': '07_geometric_and_registration', '08': '08_edge_detection', '09': '09_model_fitting',
         '10': '10_region_segmentation', '11': '11_morphological_operations',
         '12': '12_region_descriptors', '13': '13_keypoints',
         '16': '16_optical_flow_and_tracking', '17': '17_classical_ml', '18': '18_deep_learning'}

# (example, demo, {control: value} on top of the initial ones, window of the
# example or None, regular expression of its output, a value of the book for
# the numbers the example only writes on its image, or None). The number the
# expression captures must appear in the status line of the demo.
CASES = [
    ('02_01', 'lens', {}, None, r'image distance v +([\d.]+)'),
    ('02_01', 'lens', {}, None, r'photographic.*near ([\d.]+)'),
    ('02_01', 'lens', {}, None, r'one pixel.*far +([\d.]+)'),
    ('03_02', 'spaces', {}, 'HSV - Hue', None),
    ('03_02', 'spaces', {'channel': 0}, 'HSV', None),
    ('03_02', 'spaces', {'space': 0}, 'Grayscale', None),
    ('03_02', 'spaces', {'space': 2, 'channel': 0}, 'LAB', None),
    ('03_02', 'spaces', {'space': 3, 'channel': 0}, 'YCrCb', None),
    ('04_01', 'points', {}, 'Inverse (Negative)', None),
    ('04_01', 'points', {'op': 1}, 'Binary Threshold', None),
    ('04_02', 'convolution', {}, 'Box Filter (Blur)', None),
    ('04_02', 'convolution', {'preset': 1}, 'Sobel Y (Horizontal Edges)', None),
    ('04_02', 'convolution', {'preset': 2}, 'Sobel X (Vertical Edges)', None),
    ('04_03', 'bitwise', {}, 'AND (Intersection)', None),
    ('04_03', 'bitwise', {'op': 1}, 'OR (Union)', None),
    ('04_03', 'bitwise', {'op': 2}, 'XOR (Difference)', None),
    ('04_03', 'bitwise', {'op': 3}, 'NOT (Inverted)', None),
    ('04_04', 'gamma', {}, 'Gamma 0.45 (brighter)', None),
    ('04_04', 'gamma', {'g': 2.2}, 'Gamma 2.2 (darker)', None),
    ('04_04', 'gamma', {'curve': 1}, 'Logarithmic', None),
    ('04_04', 'gamma', {'curve': 2}, 'Negative', None),
    ('04_05', 'smoothing', {}, 'Median 5x5 on noisy (noise removed)', None),
    ('04_05', 'smoothing', {'filter': 0}, 'Gaussian 5x5 on noisy (smudges remain)', None),
    ('05_01', 'equalization', {}, 'Equalized Image', None),
    ('05_01', 'equalization', {'mode': 1}, 'Equalized V channel only (colors preserved)', None),
    ('05_01', 'equalization', {'mode': 2}, 'CLAHE on V channel (local, contrast limited)', None),
    ('06_01_dft_filtering', 'filtering', {}, None, r'Ideal low-pass +-([\d.]+)'),
    ('06_01_dft_filtering', 'filtering', {}, None, r'Ideal low-pass +\S+ +([\d.]+)'),
    ('06_01_dft_filtering', 'filtering', {'filter': 1}, None, r'Butterworth low-pass +-([\d.]+)'),
    ('06_01_dft_filtering', 'filtering', {'filter': 2}, None, r'Ideal high-pass +-([\d.]+)'),
    ('06_01_dft_filtering', 'filtering', {'filter': 3}, None, r'Butterworth high-pass +-([\d.]+)'),
    ('06_02', 'dct', {}, 'Compressed Reconstruction', r'PSNR: ([\d.]+)'),
    ('06_03', 'wavelet', {}, 'Denoised Image', r'wavelet: +([\d.]+)'),
    ('06_03', 'wavelet', {'rule': 0, 'view': 1}, 'Wavelet Coefficients', None),
    ('06_04', 'gabor', {}, 'Response 0 deg', None),
    ('06_04', 'gabor', {'theta': 45}, 'Response 45 deg', None),
    ('06_04', 'gabor', {'theta': 90}, 'Response 90 deg', None),
    ('06_05', 'homomorphic', {}, 'After the homomorphic filter', r'filtered: +([\d.]+)'),
    ('06_05', 'homomorphic', {}, None, r'observed: \S+ +filtered: ([\d.]+)'),
    ('07_01', 'interpolation', {}, None, r'INTER_CUBIC +-([\d.]+)'),
    ('07_01', 'interpolation', {'method': 1}, None, r'INTER_LINEAR +\S+ +([\d.]+)'),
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
    ('09_03', 'fit', {}, '2. Least squares', r'with the bird: angle ([\d.]+)'),
    ('09_03', 'fit', {'method': 1}, '3. RANSAC', r'consensus of (\d+)'),
    ('09_04', 'snake', {}, '2. Without corners', r'converged in (\d+)'),
    ('09_04', 'snake', {'corners': 1}, '3. With corners', r'(\d+) points with zero'),
    ('10_01', 'threshold', {'method': 5}, None, '171'),
    ('10_01', 'threshold', {'method': 6}, None, '218'),
    ('10_01', 'threshold', {'method': 8}, None, r'Ridler-Calvard: ([\d.]+)'),
    ('10_01', 'threshold', {'method': 9}, None, r'Bayes: ([\d.]+)'),
    ('10_02', 'components', {}, None, r'Otsu threshold value: (\d+)'),
    ('10_02', 'components', {}, None, r'Valid components[^:]*: (\d+)'),
    ('10_03', 'flood', {}, None, r'Filled (\d+) pixels at \(400, 350\)'),
    ('10_04', 'splitmerge', {}, '2. Split: leaves of the quadtree', r'(\d+) leaves'),
    ('10_04', 'splitmerge', {'view': 1}, '3. Merge with the same predicate', r'predicate: +(\d+)'),
    ('10_04', 'splitmerge', {'view': 2}, '4. Merge by difference of means', r'means: +(\d+)'),
    ('10_05', 'color', {}, None, r'Orange:.*-> ([\d.]+)%'),
    ('10_05', 'color', {'from': 58, 'to': 82}, None, r'Green:.*-> ([\d.]+)%'),
    ('10_05', 'color', {'from': 100, 'to': 130}, None, r'Blue:.*-> ([\d.]+)%'),
    ('11_01', 'morphology', {}, 'Erode and Dilate Demo', None),
    ('11_05', 'compound', {}, 'Compound Morphological Operations Demo', None),
    ('11_02', 'outline', {}, 'Morphological Contours Demo', None),
    ('11_06', 'illumination', {'op': 0}, None, r'threshold (\d+), marks'),
    ('11_06', 'illumination', {'op': 0}, None, r'marks ([\d.]+)%'),
    ('11_03', 'hitmiss', {}, 'Hit-or-Miss Demo', r'top-left: (\d+)'),
    ('11_04', 'thinning', {}, None, r'Zhang-Suen: (\d+) iterations'),
    ('11_07', 'watershed', {}, '6. Watershed lines on original', r'islands\): (\d+)'),
    ('11_07', 'watershed', {'view': 1}, '5. Watershed regions', r'holes filled: (\d+)'),
    ('11_07', 'watershed', {'view': 2}, '3. Distance transform', None),
    ('12_01', 'hull', {}, None, r'solidity +([\d.]+)'),
    ('12_01', 'hull', {}, None, r'(\d+) defect\(s\) kept'),
    ('12_05', 'hu', {}, 'Rotated + Resized (1/4)', r'matchShapes\): +([\d.]+)'),
    ('12_05', 'hu', {}, None, r'h3: orig=\S+ +trans=([\d.]+)'),
    ('13_01', 'harris', {}, 'Detected Corners (on Original)', None),
    ('13_02', 'shitomasi', {}, None, r'Detected (\d+) corners'),
    ('13_04', 'orb', {}, None, r'Features: (\d+)(?![\s\S]*Features: )'),
    ('16_03_dense_flow_horn_schunck', 'flow', {}, 'Horn-Schunck, alpha = 8', r'alpha = 8 +([\d.]+)'),
    ('16_03_dense_flow_horn_schunck', 'flow', {'alpha': 0.5}, 'Horn-Schunck, alpha = 0.5', r'alpha = 0.5 +([\d.]+)'),
    ('16_03_dense_flow_horn_schunck', 'flow', {'alpha': 30}, 'Horn-Schunck, alpha = 30', r'alpha = 30 +([\d.]+)'),
    ('16_03_dense_flow_horn_schunck', 'flow', {'method': 1}, 'Farneback', r'Farneback +([\d.]+)'),
    ('17_05', 'kmeans', {}, None, r'Compactness: (\d+)'),
    ('18_01', 'digits', {}, None, r'\((\d+) of 2500\)'),
    ('18_05', 'segment', {}, None, r'mask 2: +([\d.]+)'),
    ('18_05', 'segment', {}, None, r'mask 1: .*score ([\d.]+)'),
]

# Demos without a button to start them, and those whose example writes a caption
# on the first rows of its window
READY = ('lens', 'kmeans')
CAPTION = ('harris', 'fit', 'snake', 'hitmiss')
# Their examples reduce the window in floating point and clip it to 0-255 later,
# and the demo the other way round: the clipped pixels are not compared
CLIPPED = ('convolution', 'wavelet')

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


def watch(page, args):
    """Notes what a page asks to other servers, in the list it returns."""
    others = []
    own = (args.url, 'data:', 'blob:', 'https://api.github.com/')
    page.on('request', lambda request: request.url.startswith(own) or others.append(request.url))
    return others


def report(others, where):
    return [f'  [FAIL] {where} asks for {url}' for url in sorted(set(others))]


def check_page(chapter, args):
    from playwright.sync_api import sync_playwright
    lines, bad = [], 0
    with sync_playwright() as p:
        browser = p.chromium.launch(channel='chrome')
        page = browser.new_page(viewport={'width': 1300, 'height': 1000})
        others = watch(page, args)
        page.goto(f'{args.url}{PAGES[chapter]}/')
        started = set()
        for example, demo, values, window, pattern in CASES:
            if example[:2] != chapter:
                continue
            root = page.locator(f'[data-demo={demo}]')
            root.scroll_into_view_if_needed()
            if demo not in READY and demo not in started:
                root.locator('.cv-start').click()
                root.locator('.cv-start').wait_for(state='detached', timeout=60000)
                started.add(demo)
            if demo == 'digits':
                root.locator('.cv-reset').last.click()        # the whole test set
                page.wait_for_function("(r) => / 2500 /.test(r.querySelector('.cv-status').innerText)",
                                       arg=root.element_handle(), timeout=60000)
            else:
                root.locator('.cv-reset').first.click()
            root.evaluate(SET, values)
            page.wait_for_timeout(150)
            page.wait_for_function('() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(() => r(true))))')
            page.wait_for_function('(r) => !r.dataset.busy', arg=root.element_handle(), timeout=30000)
            folder = sorted(glob.glob(os.path.join(args.captures, example + '*')))[0]
            what, ok = '', True
            if window:
                titles = dict(reversed(l.split('\t', 1)) for l in
                              open(os.path.join(folder, 'windows.tsv')).read().splitlines())
                want = cv2.imread(os.path.join(folder, titles[window] + '.png'))
                data = root.locator('.cv-panels figure').nth(1).locator('canvas').evaluate("(c) => c.toDataURL('image/png')")
                got = cv2.imdecode(np.frombuffer(base64.b64decode(data.split(',')[1]), np.uint8), 1)
                clipped = fit(((got == 0) | (got == 255)).astype(np.float32)).max(axis=2) > 0
                if got.shape != want.shape:
                    got = fit(got)
                if got.shape != want.shape:
                    ok, what = False, f'size {got.shape} against {want.shape}'
                else:
                    off = np.abs(got.astype(int) - want).max(axis=2)
                    if demo in CAPTION:
                        off = off[40:]
                    elif demo in CLIPPED:
                        off = off[~clipped]
                    # The browser has OpenCV 4.10 and Ubuntu 24.04 has 4.6, which
                    # covers a few pixels less along thick lines: up to 0.1 %
                    ok = (off > 2).mean() < 1e-3
                    what = f'{100 * (off > 2).mean():.3f} % of the pixels differ (largest {off.max()})'
            if pattern:
                output = open(os.path.join(folder, 'output.txt')).read()
                found = re.search(pattern, output)
                number = pattern if pattern.isdigit() else found.group(1) if found else 'nothing'
                text = root.inner_text().replace(',', '.') if demo == 'lens' else \
                    ' '.join(root.locator('.cv-status, .cv-table').all_inner_texts()).replace(',', '.')
                shown = [float(x) for x in re.findall(r'\d+(?:\.\d+)?', text)]
                # The demo may show fewer decimals than the example
                same = number != 'nothing' and any(
                    abs(float(x) - float(number)) <= (0.5 * 10 ** -len(x.partition('.')[2]) + 1e-9
                                                     if '.' in x else 0)
                    for x in re.findall(r'\d+(?:\.\d+)?', text))
                ok, what = ok and same, (what + ' · ' if what else '') + f'example {number}, demo "{text if demo != "lens" else shown}"'
            bad += not ok
            lines.append(f'  [{"ok  " if ok else "FAIL"}] {example} {demo} {values or ""}: {what}')
        lines += report(others, PAGES[chapter])
        bad += len(set(others))
        browser.close()
    return lines, bad


# Start page of each language, query and a word of the title of the first result
SEARCHES = [('', 'edge detection', 'Edge'), ('', '2.1', ''),
            ('es/', 'detección de bordes', 'bordes'), ('es/', 'nube de puntos', 'puntos'),
            ('es/', 'descriptores', 'Descriptores')]


def check_search(args):
    from playwright.sync_api import sync_playwright
    lines, bad = [], 0
    with sync_playwright() as p:
        browser = p.chromium.launch(channel='chrome')
        page = browser.new_page()
        others = watch(page, args)
        for start, query, title in SEARCHES:
            page.goto(args.url + start)
            page.locator('.md-search__input').click()
            # The whole query at once: typed letter by letter, the results of "nub" come first
            page.locator('.md-search__input').fill(query)
            page.keyboard.press('End')
            first = page.locator('.md-search-result__item').first
            try:
                first.wait_for(timeout=15000)
                found = first.inner_text().strip().split('\n')[0]
            except Exception:
                found = 'nothing'
            ok = found != 'nothing' and title in found
            bad += not ok
            lines.append(f'  [{"ok  " if ok else "FAIL"}] search "{query}": {found}')
        # The chapter of the clouds has no case above, and is the one that uses three.js
        page.goto(args.url + 'es/15_3d_and_point_clouds/')
        scene = page.locator('[data-demo="scene"]').first
        scene.scroll_into_view_if_needed()
        try:
            scene.locator('canvas').first.wait_for(timeout=30000)
            drawn = True
        except Exception:
            drawn = False
        bad += not drawn
        lines.append(f'  [{"ok  " if drawn else "FAIL"}] the first cloud of chapter 15 is drawn')
        lines += report(others, 'the search or chapter 15')
        bad += len(set(others))
        browser.close()
    return lines, bad


def main():
    parser = argparse.ArgumentParser(description=__doc__.split('\n\n')[0].strip())
    parser.add_argument('--captures', required=True)
    parser.add_argument('--url', default='http://127.0.0.1:8931/')
    args = parser.parse_args()
    bad = 0
    with concurrent.futures.ProcessPoolExecutor(4) as pool:
        for lines, n in pool.map(check_page, PAGES, [args] * len(PAGES)):
            print('\n'.join(lines), flush=True)
            bad += n
    print(f'{len(CASES)} comparisons, {bad} different')
    lines, lost = check_search(args)
    print('\n'.join(lines))
    return 1 if bad or lost else 0


if __name__ == '__main__':
    sys.exit(main())
