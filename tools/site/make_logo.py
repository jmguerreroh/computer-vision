#!/usr/bin/env python3
"""
Draws the candidate logos of the website, as SVG, in the colors of the
course slides (cv_book/slides/beamerthemeurjc.sty): red CB0017, black and the
two greys. No institutional logo: the mark is the repository's own.

Six concepts, each tied to the material of the book:

  aperture   a camera diaphragm with a 3x3 pixel grid in its opening
  pixel_eye  an eye rasterized into square pixels, the pupil in red
  pinhole    the inverted projection through a pinhole (chapter 2)
  keypoints  circles with an orientation line, as 13_04 draws ORB features
  histogram  grey-level bars with the cumulative curve in red (chapter 5)
  monogram   the letters C and V on a pixel grid, the tip of the V in red

For each one it writes the square mark (also the favicon) and the mark with
the name beside it, on light and on dark backgrounds:

  python3 tools/site/make_logo.py                 # into tools/site/logo/
  python3 tools/site/make_logo.py --out /tmp/logos --only pinhole

Only the standard library is needed.
"""

import argparse
import math
import os

RED = '#CB0017'
# 'pixel' is the grey of the pixel grids, the same medium grey on both
# backgrounds: the dark grey of the slides vanishes on black, and the light
# one on white at favicon size.
LIGHT = {'bg': '#FFFFFF', 'fg': '#000000', 'mid': '#555654', 'soft': '#C6C7C6',
         'pixel': '#A9AAA8', 'paper': '#F7F7F6', 'red': RED}
DARK = {'bg': '#000000', 'fg': '#FFFFFF', 'mid': '#A9AAA8', 'soft': '#555654',
        'pixel': '#A9AAA8', 'paper': '#1A1A1A', 'red': RED}

BLADE_CUT = 5          # width of the cuts between the diaphragm's blades

NAME = 'computer vision'
TAGLINE = 'examples · OpenCV · PCL · ROS 2'
FONT = "'Source Sans 3', 'Helvetica Neue', Arial, sans-serif"


def svg(width, height, body, bg=None):
    rect = f'<rect width="{width}" height="{height}" fill="{bg}"/>' if bg else ''
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width} {height}" '
            f'width="{width}" height="{height}">{rect}{body}</svg>\n')


# --- The six marks, each drawn in a 256 x 256 box ---------------------------------

def aperture(c):
    cx = cy = 128
    out = [f'<circle cx="{cx}" cy="{cy}" r="118" fill="{c["fg"]}"/>']
    # Hexagonal opening, and one blade edge from each corner to the rim: the
    # pinwheel of a real diaphragm.
    hexagon = [(cx + 58 * math.cos(math.radians(60 * i + 15)),
                cy + 58 * math.sin(math.radians(60 * i + 15))) for i in range(6)]
    for i, (x, y) in enumerate(hexagon):
        nx, ny = hexagon[(i + 1) % 6]
        dx, dy = nx - x, ny - y
        norm = math.hypot(dx, dy)
        ex, ey = x + dx / norm * 140, y + dy / norm * 140
        # In the color of the background, so that they read as the cuts
        # between the blades of a real diaphragm.
        out.append(f'<line x1="{x:.1f}" y1="{y:.1f}" x2="{ex:.1f}" y2="{ey:.1f}" '
                   f'stroke="{c["bg"]}" stroke-width="{BLADE_CUT}"/>')
    out.append(f'<circle cx="{cx}" cy="{cy}" r="118" fill="none" stroke="{c["fg"]}" '
               f'stroke-width="6"/>')
    points = ' '.join(f'{x:.1f},{y:.1f}' for x, y in hexagon)
    out.append(f'<polygon points="{points}" fill="{c["bg"]}"/>')
    # 3x3 pixels in the opening, the centre one red
    step, size = 22, 19
    for r in range(3):
        for k in range(3):
            fill = c['red'] if (r, k) == (1, 1) else c['pixel']
            out.append(f'<rect x="{cx - 1.5 * step + k * step + 1.5:.1f}" '
                       f'y="{cy - 1.5 * step + r * step + 1.5:.1f}" width="{size}" '
                       f'height="{size}" fill="{fill}"/>')
    return ''.join(out)


def pixel_eye(c):
    out = []
    n, step, size, start = 14, 16, 14, 16
    for r in range(n):
        for k in range(n):
            x, y = start + k * step + step / 2, start + r * step + step / 2
            u, v = (x - 128) / 112, (y - 128) / 112
            lid = 0.58 * (1 - u * u)                  # half-height of the almond
            if abs(v) > lid:
                continue
            d = math.hypot(u, v)
            if d < 0.17:
                fill = c['red']
            elif d < 0.40:
                fill = c['fg']
            elif abs(v) > lid - 0.13:
                fill = c['fg']                         # the outline of the lids
            else:
                fill = c['soft']
            out.append(f'<rect x="{x - size / 2:.1f}" y="{y - size / 2:.1f}" '
                       f'width="{size}" height="{size}" fill="{fill}"/>')
    return ''.join(out)


def pinhole(c):
    # The object stands at x=44, the hole is at (128, 128) and the image plane
    # at x=212: same distance on both sides, so the image is the object turned
    # upside down, at the same size. Each ray goes from a point of the object
    # through the hole to its image.
    ox, ix, hx, hy = 44, 212, 128, 128
    tip, foot = 72, 180
    image = lambda y: hy + (hy - y) * (ix - hx) / (hx - ox)  # noqa: E731
    out = [
        # the wall with its hole, and the image plane
        f'<rect x="122" y="36" width="12" height="80" fill="{c["fg"]}"/>',
        f'<rect x="122" y="140" width="12" height="80" fill="{c["fg"]}"/>',
        f'<line x1="{ix}" y1="40" x2="{ix}" y2="216" stroke="{c["soft"]}" stroke-width="4"/>',
        # the rays of the tip (solid) and the foot (dashed)
        f'<line x1="{ox}" y1="{tip}" x2="{ix}" y2="{image(tip)}" stroke="{c["red"]}" '
        f'stroke-width="3"/>',
        f'<line x1="{ox}" y1="{foot}" x2="{ix}" y2="{image(foot)}" stroke="{c["red"]}" '
        f'stroke-width="3" stroke-dasharray="7 6"/>',
        # the object, upright, and its image, upside down
        f'<line x1="{ox}" y1="{foot}" x2="{ox}" y2="{tip + 24}" stroke="{c["red"]}" '
        f'stroke-width="10" stroke-linecap="round"/>',
        f'<polygon points="{ox},{tip} {ox - 14},{tip + 28} {ox + 14},{tip + 28}" '
        f'fill="{c["red"]}"/>',
        f'<line x1="{ix}" y1="{image(foot)}" x2="{ix}" y2="{image(tip) - 24}" '
        f'stroke="{c["fg"]}" stroke-width="10" stroke-linecap="round"/>',
        f'<polygon points="{ix},{image(tip)} {ix - 14},{image(tip) - 28} '
        f'{ix + 14},{image(tip) - 28}" fill="{c["fg"]}"/>',
    ]
    return ''.join(out)


def keypoints(c):
    # (x, y, radius, orientation in degrees): a ring of features of mixed scale
    features = [(128, 128, 46, -35), (64, 78, 26, 20), (196, 70, 20, 140),
                (206, 168, 30, 250), (128, 214, 18, 80), (52, 180, 22, 310),
                (100, 40, 12, 200), (160, 118, 9, 0)]
    out = []
    for i, (x, y, r, a) in enumerate(features):
        color = c['red'] if i == 0 else c['fg']
        width = 7 if i == 0 else 4
        ex, ey = x + r * math.cos(math.radians(a)), y + r * math.sin(math.radians(a))
        out.append(f'<circle cx="{x}" cy="{y}" r="{r}" fill="none" stroke="{color}" '
                   f'stroke-width="{width}"/>')
        out.append(f'<line x1="{x}" y1="{y}" x2="{ex:.1f}" y2="{ey:.1f}" stroke="{color}" '
                   f'stroke-width="{width}" stroke-linecap="round"/>')
    return ''.join(out)


def histogram(c):
    heights = [18, 40, 78, 128, 168, 150, 104, 60, 30]
    out = [f'<line x1="24" y1="222" x2="232" y2="222" stroke="{c["fg"]}" stroke-width="6" '
           f'stroke-linecap="round"/>']
    width, gap, x0 = 18, 5, 26
    total, acc, curve = sum(heights), 0, []
    for i, h in enumerate(heights):
        x = x0 + i * (width + gap)
        # grey levels from dark to light, as the bins of an 8-bit histogram
        level = int(30 + 190 * i / (len(heights) - 1))
        shade = f'#{level:02X}{level:02X}{level:02X}'
        if c is DARK:
            shade = f'#{255 - level // 2:02X}{255 - level // 2:02X}{255 - level // 2:02X}'
        out.append(f'<rect x="{x}" y="{216 - h}" width="{width}" height="{h}" fill="{shade}" '
                   f'stroke="{c["fg"]}" stroke-width="2"/>')
        acc += h
        curve.append((x + width, 216 - 184 * acc / total))
    path = 'M26,216 ' + ' '.join(f'L{x:.1f},{y:.1f}' for x, y in curve)
    out.append(f'<path d="{path}" fill="none" stroke="{c["red"]}" stroke-width="7" '
               f'stroke-linejoin="round" stroke-linecap="round"/>')
    return ''.join(out)


def monogram(c):
    letters = {'C': ['.###.', '#...#', '#....', '#....', '#....', '#...#', '.###.'],
               'V': ['#...#', '#...#', '#...#', '#...#', '.#.#.', '.#.#.', '..#..']}
    step, size = 20, 17
    cols = 11
    x0, y0 = 128 - cols * step / 2, 128 - 7 * step / 2
    out = []
    for li, letter in enumerate('CV'):
        for r, row in enumerate(letters[letter]):
            for k, ch in enumerate(row):
                if ch != '#':
                    continue
                fill = c['red'] if (letter, r, k) == ('V', 6, 2) else c['fg']
                x = x0 + (li * 6 + k) * step + (step - size) / 2
                y = y0 + r * step + (step - size) / 2
                out.append(f'<rect x="{x:.1f}" y="{y:.1f}" width="{size}" height="{size}" '
                           f'fill="{fill}"/>')
    # a faint scan line through the middle row, as a raster being read
    out.append(f'<rect x="{x0 - 8:.1f}" y="{128 - 1.5:.1f}" width="{cols * step + 16}" '
               f'height="3" fill="{c["red"]}" opacity="0.35"/>')
    return ''.join(out)


MARKS = {'aperture': aperture, 'pixel_eye': pixel_eye, 'pinhole': pinhole,
         'keypoints': keypoints, 'histogram': histogram, 'monogram': monogram}


def wordmark(draw, c):
    """The mark with the name and the tagline beside it, as on the slide cover."""
    body = (f'<g>{draw(c)}</g>'
            f'<rect x="290" y="78" width="96" height="6" fill="{c["red"]}"/>'
            f'<text x="288" y="150" font-family="{FONT}" font-size="66" font-weight="700" '
            f'fill="{c["fg"]}">{NAME}</text>'
            f'<text x="290" y="194" font-family="{FONT}" font-size="26" '
            f'fill="{c["mid"]}">{TAGLINE}</text>')
    return svg(820, 256, body, c['bg'])


def main():
    parser = argparse.ArgumentParser(description=__doc__.split('\n\n')[0].strip())
    parser.add_argument('--out', default=os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                                      'logo'))
    parser.add_argument('--only', choices=sorted(MARKS), help='draw only this concept')
    args = parser.parse_args()
    os.makedirs(args.out, exist_ok=True)
    for name, draw in MARKS.items():
        if args.only and name != args.only:
            continue
        for suffix, c in (('', LIGHT), ('-dark', DARK)):
            with open(os.path.join(args.out, f'{name}{suffix}.svg'), 'w') as f:
                f.write(svg(256, 256, draw(c), c['bg'] if suffix else None))
            with open(os.path.join(args.out, f'{name}-wordmark{suffix}.svg'), 'w') as f:
                f.write(wordmark(draw, c))
        print('written', name)


if __name__ == '__main__':
    main()
