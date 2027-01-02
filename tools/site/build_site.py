#!/usr/bin/env python3
"""
Builds the website of the repository from the example guides.

The guides in guides/en and guides/es are the only source: this script copies
them into tools/site/_build/docs, adapts what only makes sense on GitHub, and
runs MkDocs (tools/site/mkdocs.yml) to write the site into
tools/site/_build/site. Editing a guide and building again updates the site;
the GitHub workflow .github/workflows/site.yml does that on every push.

What it changes on the way, and only in the copy:

  - Links into the repository (../../08_edge_detection/...) point to GitHub,
    since the code is not part of the site.
  - The line of links to the other language and to the index goes away: the
    site has a language selector and a menu.
  - "<a id="08_01"></a>" followed by "## 08_01 · Operador Sobel" becomes one
    heading with that id, drawn like the title band of a slide with the label
    "Example 08_01" on its right.
  - The chapter title "# Capítulo 8 · Detección de bordes" becomes the title
    with the chapter number above it, as on the cover of the slides.
  - The guides index (README.md) becomes the home page: the cover, and one
    card per chapter, read from its table.
  - A translated page whose original has changed since says so below its title
    (tools/check_translations.py). It is published all the same, and a page
    that is not translated is shown in the original language.

The logo is drawn by make_logo.py when the site is built; the diaphragm was
chosen among its concepts. The libraries and the fonts of the pages are brought
by vendor.py, the only step that needs the network, and only the first time.

  pip install -r tools/site/requirements.txt
  python3 tools/site/build_site.py            # build into tools/site/_build/site
  python3 tools/site/build_site.py --serve    # and serve it on localhost:8000
"""

import argparse
import concurrent.futures
import glob
import html
import json
import os
import re
import shutil
import struct
import subprocess
import sys

import cv2
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
GUIDES = os.path.join(ROOT, 'guides')
BUILD = os.path.join(HERE, '_build')
DOCS = os.path.join(BUILD, 'docs')

REPO_URL = 'https://github.com/jmguerreroh/computer-vision'
BRANCH = 'master'
SITE_URL = 'https://jmguerreroh.github.io/computer-vision/'
LANGS = ['en', 'es']

sys.path[:0] = [HERE, os.path.join(ROOT, 'tools')]
import check_translations as translations  # noqa: E402
import make_logo  # noqa: E402
import vendor  # noqa: E402

TEXT = {
    'en': {
        'chapter': 'Chapter', 'example': 'example', 'examples': 'examples',
        'kicker': 'The code of the book', 'title': 'Computer Vision for Robotics',
        'lead': 'More than 90 examples in C++ with OpenCV, PCL and ROS 2. See what each one does, '
                'try many of them in the browser, and follow the guides to run them and change '
                'them on your own computer.',
        'guides': 'Example guides', 'code': 'Code', 'github': 'See the code on GitHub',
        'start': 'See the chapters', 'install': 'Installation', 'demo': 'Try it here',
        'windows': 'What it shows', 'ros2_windows': 'What goes in and what comes out', 'scene': 'Its clouds in 3D',
        'ros2_scene': 'Its result in 3D',
    },
    'es': {
        'chapter': 'Capítulo', 'example': 'ejemplo', 'examples': 'ejemplos',
        'kicker': 'El código del libro', 'title': 'Visión Artificial para Robótica',
        'lead': 'Más de 90 ejemplos en C++ con OpenCV, PCL y ROS 2. Mira qué hace cada uno, prueba '
                'muchos en el navegador y sigue las guías para ejecutarlos y modificarlos en '
                'tu equipo.',
        'guides': 'Guías de los ejemplos', 'code': 'Código', 'github': 'Ver el código en GitHub',
        'start': 'Ver los capítulos', 'install': 'Instalación', 'demo': 'Pruébalo aquí',
        'windows': 'Lo que muestra',
        'ros2_windows': 'Lo que entra y lo que sale', 'scene': 'Sus nubes en 3D',
        'ros2_scene': 'Su resultado en 3D',
    },
}

# The examples with an interactive demo, drawn by the scripts of theme/
DEMOS = {
    '02_01': 'lens', '03_02': 'spaces',
    '04_01': 'points', '04_02': 'convolution', '04_03': 'bitwise', '04_04': 'gamma',
    '04_05': 'smoothing', '05_01': 'equalization', '06_01': 'filtering', '06_02': 'dct',
    '06_03': 'wavelet', '06_04': 'gabor', '06_05': 'homomorphic', '07_01': 'interpolation',
    '07_02': 'affine', '07_03': 'perspective', '08_01': 'sobel', '08_02': 'canny',
    '08_03': 'laplacian', '08_04': 'contours', '09_01': 'lines', '09_02': 'circles',
    '09_03': 'fit', '09_04': 'snake', '10_01': 'threshold', '10_02': 'components',
    '10_03': 'flood', '10_04': 'splitmerge', '10_05': 'color', '11_01': 'morphology',
    '11_02': 'outline', '11_03': 'hitmiss', '11_04': 'thinning', '11_05': 'compound',
    '11_06': 'illumination', '11_07': 'watershed', '12_01': 'hull', '12_05': 'hu',
    '13_01': 'harris', '13_02': 'shitomasi', '13_04': 'orb', '15_06': 'icp', '15_08': 'head',
    '16_03': 'flow', '16_05': 'kalman', '17_01': 'knn', '17_05': 'kmeans',
    '18_01': 'digits', '18_05': 'segment',
}

# Windows captured once and versioned in tools/site/static/, in the format of
# --capture: 15_05 needs a 350 MB sequence that is not in the repository.
STATIC = os.path.join(HERE, 'static')

# The packages of chapter 19, which do not run when the site is built: they show
# the images of their guides and what make_ros2_data.py prepared.
ROS2_WINDOWS = {
    'opencv_demo': [('fruits', '/color/image'), ('fruits_grey', '/image_processed')],
    'transport_demo': [('fruits', '/color/image'), ('fruits_grey', '/image_processed')],
    'sync_demo': [('left', 'Left Image'), ('right', 'Right Image')],
    'launch_demo': [('color', '/color/image · TUM RGB-D, CC BY 4.0'),
                    ('depth', '/stereo/depth · TUM RGB-D, CC BY 4.0')],
}
ROS2_SCENES = {'launch_demo': 'ros2/frame.json', 'pcl_demo': 'ros2/processed.json',
               'slam_demo': 'ros2/map.json'}

# The names of windows and clouds in Spanish, since the programs have them in
# English. Without the "1. " that some begin with.
with open(os.path.join(HERE, 'titles_es.json'), encoding='utf-8') as names:
    TITLES_ES = json.load(names)

CAPTURED = {}             # filled by write_captures(): what each example shows

LINK = re.compile(r'\]\(([^)\s]+)\)')
NAV_LINE = re.compile(r'^\s*(\[[^\]]+\]\((\.\./(en|es)/[^)]*|README\.md)\)\s*(·\s*)?)+$')


def repo_link(target, lang):
    """Where a link of a guide points once on the site."""
    if re.match(r'^[a-z]+:', target) or target.startswith('#'):
        return target
    path, _, frag = target.partition('#')
    anchor = '#' + frag if frag else ''
    if path == 'README.md':
        return 'index.md' + anchor
    if path.startswith('../en/') or path.startswith('../es/'):
        other = path[3:5]
        page = path[6:]
        return f'../{other}/' + ('index.md' if page == 'README.md' else page) + anchor
    if path.startswith('../../'):
        rel = os.path.normpath(os.path.join('guides', lang, path)).replace(os.sep, '/')
        if rel == 'README.md':
            return REPO_URL + anchor
        kind = 'tree' if os.path.isdir(os.path.join(ROOT, rel)) else 'blob'
        return f'{REPO_URL}/{kind}/{BRANCH}/{rel.rstrip("/")}{anchor}'
    return target


def original_url(name):
    """The address of the original of a page, in English, for the notice of its translation.

    Written in full: the pages of each language are built apart, and MkDocs
    takes a link from one to the other as broken.
    """
    return SITE_URL + ('' if name == 'README.md' else name.replace('.md', '/'))


def translate(title, lang):
    """The name of a window or cloud in the language of the page."""
    number, name = re.match(r'(\d+\. )?(.*)', title).groups('')
    if lang == 'en' or name.startswith('/'):          # a topic is not translated
        return title
    if name not in TITLES_ES:
        print(f'tools/site/titles_es.json: no Spanish name for "{name}"')
        return title
    return number + TITLES_ES[name]


def extras(example, lang):
    """What the site adds to an example, between its summary and its first section."""
    t, out = TEXT[lang], []
    # Raw HTML is not rewritten by MkDocs: the way to the assets is spelled out
    assets = '../' * ((lang != 'en') + (PAGE_SUFFIX == '/')) + 'assets/'
    if example in DEMOS:
        out += [f'### {t["demo"]}', f'<div class="cv-demo" data-demo="{DEMOS[example]}"></div>']
    captured = CAPTURED.get(example, {'windows': [], 'views': []})
    if captured['views'] and example not in DEMOS:
        out += [f'### {t["scene"]}',
                f'<div class="cv-demo" data-demo="scene" data-scene="scenes/{example}.json"></div>']
    if example in ROS2_SCENES:
        out += [f'### {t["ros2_scene"]}',
                f'<div class="cv-demo" data-demo="scene" data-scene="{ROS2_SCENES[example]}"></div>']
    if example in ROS2_WINDOWS:
        windows = []
        for name, title in ROS2_WINDOWS[example]:
            small = cv2.imread(os.path.join(DOCS, 'assets', 'demos', 'ros2', name + '_small.webp'))
            windows.append((f'ros2/{name}.webp', title, small.shape[1], small.shape[0]))
        out += [f'### {t["ros2_windows"]}',
                gallery(windows, lang).replace('{assets}captures/', assets + 'demos/')]
    if captured['windows']:
        out += [f'### {t["windows"]}', gallery(captured['windows'], lang).replace('{assets}', assets)]
    return ''.join(part + '\n\n' for part in out)


def adapt(text, lang, name):
    t = TEXT[lang]
    lines = text.split('\n')
    out = []
    example = None           # the one being read, until its first section
    i = 0
    while i < len(lines):
        line = lines[i]
        if example and line.startswith('### '):
            out.append(extras(example, lang))
            example = None
        # The line of links to the other language and to the index, and the rule
        # that announces the same line at the end of the page
        if NAV_LINE.match(line):
            if out and out[-1].strip() == '':
                out.pop()
            if out and out[-1].strip() == '---':
                out.pop()
            i += 1
            continue
        # The chapter title, with its number above it
        m = re.match(r'^# (Chapter|Capítulo) (\d+) · (.+)$', line)
        if m and i < 3:
            out.append(f'---\ntitle: "{m.group(2)} · {m.group(3)}"\n---\n')
            out.append(f'<p class="kicker">{t["chapter"]} {m.group(2)}</p>\n')
            out.append(f'# {m.group(3)}')
            i += 1
            continue
        # An anchor followed by the heading of its example
        a = re.match(r'^<a id="([^"]+)"></a>\s*$', line)
        if a and i + 1 < len(lines) and lines[i + 1].startswith('## '):
            heading = lines[i + 1][3:]
            label, sep, title = heading.partition(' · ')
            example = label
            if sep:
                out.append(f'## {title} {{#{a.group(1)} .example data-ex="{label}"}}')
            else:
                out.append(f'## {heading} {{#{a.group(1)}}}')
            i += 2
            continue
        out.append(LINK.sub(lambda mm: '](' + repo_link(mm.group(1), lang) + ')', line))
        i += 1
    return '\n'.join(out)


PAGE_SUFFIX = '/'          # '.html' with --preview, where pages are plain files


def page_url(page):
    """The address of a guide page, as written in raw HTML that MkDocs leaves as is."""
    return page.replace('.md', PAGE_SUFFIX)


def home(text, lang):
    """The guides index as the home page: the cover, then a card per chapter."""
    t = TEXT[lang]
    rows = re.findall(r'^\|\s*(\d+)\s*\|\s*\[([^\]]+)\]\(([^)]+)\)\s*\|\s*(\d+)\s*\|'
                      r'\s*\[`([^`]+)`\]\(([^)]+)\)\s*\|$', text, flags=re.M)
    cards = []
    for num, title, page, count, folder, code in rows:
        cards.append(
            f'<a class="chapter-card" href="{page_url(page)}">'
            f'<span class="num">{num}</span><span class="name">{title}</span>'
            f'<span class="meta">{count} {t["example"] if count == "1" else t["examples"]} · '
            f'<code>{folder}</code></span></a>')
    # What the index says around its table stays, as the introduction
    intro = re.split(r'^\|', text, maxsplit=1, flags=re.M)[0]
    intro = '\n'.join(intro.split('\n')[1:])            # without its "# " title
    after = text.split('\n')
    tail = '\n'.join(l for l in after[[i for i, l in enumerate(after) if l.startswith('|')][-1] + 1:])
    front = (f'---\ntemplate: home.html\ntitle: {t["title"]}\nhide:\n  - navigation\n  - toc\n'
             f'hero_kicker: "{t["kicker"]}"\nhero_title: "{t["title"]}"\nhero_lead: "{t["lead"]}"\n'
             f'hero_github: "{t["github"]}"\nhero_start: "{t["start"]}"\nhero_first: "#chapters"\n'
             f'hero_install: "{t["install"]}"\nhero_install_page: "{page_url("installation.md")}"\n---\n')
    # The index's own title opens the content: the cover already shows the
    # book's, and without a heading of its own MkDocs would repeat it here.
    title = text.split('\n', 1)[0].lstrip('# ').strip()
    body = (f'# {title}\n' + adapt(intro, lang, 'README.md') + '\n\n'
            '<div class="chapter-grid" id="chapters">\n' + '\n'.join(cards) + '\n</div>\n\n'
            + adapt(tail, lang, 'README.md'))
    return front + body


def write_assets():
    assets = os.path.join(DOCS, 'assets')
    os.makedirs(assets, exist_ok=True)
    draw = make_logo.MARKS['aperture']
    # The logo on white. The README of the repository links to it
    with open(os.path.join(assets, 'favicon.svg'), 'w') as f:
        f.write(make_logo.svg(256, 256, draw(make_logo.LIGHT)))
    # The icon of the tab: white when the system is dark, since the tabs are too.
    # A file of its own, because the README picks the logo by the theme of GitHub
    with open(os.path.join(assets, 'tab-icon.svg'), 'w') as f:
        f.write(make_logo.svg(256, 256, (
            '<style>.night{display:none}@media (prefers-color-scheme:dark)'
            '{.day{display:none}.night{display:inline}}</style>'
            f'<g class="day">{draw(make_logo.LIGHT)}</g>'
            f'<g class="night">{draw(make_logo.DARK)}</g>')))
    with open(os.path.join(assets, 'logo-header.svg'), 'w') as f:
        f.write(make_logo.svg(256, 256, draw(make_logo.DARK)))
    with open(os.path.join(assets, 'logo-cover.svg'), 'w') as f:
        f.write(make_logo.svg(256, 256, draw(make_logo.DARK)))
    for name in os.listdir(os.path.join(HERE, 'theme')):
        shutil.copy(os.path.join(HERE, 'theme', name), assets)
    vendor.install(os.path.join(assets, 'vendor'), os.path.join(BUILD, 'vendor'))


def ply_points(path):
    """The x y z of an ASCII PLY."""
    lines = open(path).read().split('\n')
    count = next(int(l.split()[2]) for l in lines if l.startswith('element vertex'))
    first = lines.index('end_header') + 1
    return [float(v) for l in lines[first:first + count] for v in l.split()[:3]]


def pcd_points(path):
    """The bytes of a binary PCD whose only fields are x y z, already float32."""
    raw = open(path, 'rb').read()
    header, _, body = raw.partition(b'DATA binary\n')
    if b'\nFIELDS x y z\n' not in header or b'\nSIZE 4 4 4\n' not in header:
        raise ValueError(f'{path}: expected a binary PCD with x y z')
    return body[:12 * int(re.search(rb'\nPOINTS (\d+)', header).group(1))]


def salt_and_pepper(image, amount):
    """The noise of 04_05, with the generator cv::RNG(12345) of the example."""
    noisy, state = image.copy(), 12345
    rows, cols = image.shape[:2]

    def uniform(limit):
        nonlocal state
        state = (state & 0xFFFFFFFF) * 4164903690 + (state >> 32) & 0xFFFFFFFFFFFFFFFF
        return (state & 0xFFFFFFFF) % limit

    for i in range(int(amount * rows * cols)):
        y = uniform(rows)
        noisy[y, uniform(cols)] = 255 if i % 2 == 0 else 0
    return noisy


def write_webp(path, image, quality=101):
    """Lossless by default: a demo must start from the pixels the example reads."""
    if not cv2.imwrite(path, image, [cv2.IMWRITE_WEBP_QUALITY, quality]):
        raise SystemExit(f'cannot write {path}')


def write_small(path, image, width=640):
    """The version a page shows, no wider than `width`. Returns its size."""
    scale = min(1, width / image.shape[1])
    if scale < 1:
        image = cv2.resize(image, None, fx=scale, fy=scale, interpolation=cv2.INTER_AREA)
    write_webp(path, image, 82)
    return image.shape[1], image.shape[0]


def write_demo_data():
    """What the demos load: the images and clouds of the examples, from data/."""
    data, out = os.path.join(ROOT, 'data'), os.path.join(DOCS, 'assets', 'demos')
    os.makedirs(out, exist_ok=True)
    # NAME: in color; NAME_read: as cv::IMREAD_GRAYSCALE gives it; NAME_cvt:
    # through cv::cvtColor. The last two differ by one level in many pixels,
    # and each example uses one of them.
    wanted = {'digits_read'}
    for script in glob.glob(os.path.join(HERE, 'theme', '*.js')):
        wanted |= set(re.findall(r"image: '(\w+)\.webp'", open(script).read()))

    def convert(name):
        stem, _, kind = name.rpartition('_')
        if kind not in ('read', 'cvt', 'noisy'):
            stem, kind = name, ''
        source = next(p for p in (os.path.join(data, folder, stem + e)
                                  for folder in ('', 'stereo_chessboard') for e in ('.png', '.jpg'))
                      if os.path.exists(p))
        image = cv2.imread(source, cv2.IMREAD_GRAYSCALE if kind == 'read' else cv2.IMREAD_COLOR)
        if kind == 'cvt':
            image = cv2.cvtColor(image, cv2.COLOR_BGR2GRAY)
        elif kind == 'noisy':
            image = salt_and_pepper(image, 0.05)
        write_webp(os.path.join(out, name + '.webp'), image)
        # The page shows this one: the lossless one, up to 3 MB, is only
        # downloaded when the reader runs the demo
        write_small(os.path.join(out, name + '_small.webp'), image)

    with concurrent.futures.ThreadPoolExecutor() as pool:
        list(pool.map(convert, sorted(wanted)))
    for name in ('parasaurolophus_source', 'parasaurolophus_target'):
        values = ply_points(os.path.join(data, name + '.ply'))
        with open(os.path.join(out, name + '.bin'), 'wb') as f:
            f.write(struct.pack(f'<{len(values)}f', *values))
    with open(os.path.join(out, 'head.bin'), 'wb') as f:
        f.write(pcd_points(os.path.join(data, 'pcl_data', 'head.pcd')))
    # The network of 18_01, and what make_segment_data.py prepared for 18_05
    shutil.copy(os.path.join(data, 'digits_cnn.onnx'), out)
    shutil.copytree(os.path.join(HERE, 'segment'), os.path.join(out, 'segment'))
    ros2 = os.path.join(HERE, 'ros2')
    shutil.copytree(ros2, os.path.join(out, 'ros2'))
    # What the image nodes receive and publish with the commands of their guides
    fruits = cv2.imread(os.path.join(data, 'fruits.jpg'))
    for name, image in (('fruits', fruits), ('fruits_grey', cv2.cvtColor(fruits, cv2.COLOR_BGR2GRAY)),
                        ('left', cv2.imread(os.path.join(data, 'aloe_left.jpg'))),
                        ('right', cv2.imread(os.path.join(data, 'aloe_right.jpg')))):
        write_webp(os.path.join(out, 'ros2', name + '.webp'), image, 88)
        write_small(os.path.join(out, 'ros2', name + '_small.webp'), image)
    for name in ('color', 'depth'):
        write_small(os.path.join(out, 'ros2', name + '_small.webp'),
                    cv2.imread(os.path.join(ros2, name + '.webp')))


# --- What the examples show, captured by tools/ci/run_examples.py --capture -------

# The seven demos of 15_09, by the option that starts each one
VIEWS_15_09 = {
    's': ('-s · plain cloud', '-s · nube simple'),
    'r': ('-r · colors of the points', '-r · colores de los puntos'),
    'c': ('-c · one custom color', '-c · un color elegido'),
    'n': ('-n · with normals', '-n · con normales'),
    'a': ('-a · with shapes', '-a · con figuras'),
    'v': ('-v · two viewports', '-v · dos vistas'),
    'i': ('-i · interactive', '-i · interactivo'),
}
MAX_POINTS = 120000       # of a 3D view; larger clouds are thinned at random


def ply_cloud(path):
    """The points and colors of an ASCII or binary PLY with x y z and red green blue."""
    raw = open(path, 'rb').read()
    header, _, body = raw.partition(b'end_header\n')
    lines = header.decode().split('\n')
    count = next(int(l.split()[2]) for l in lines if l.startswith('element vertex'))
    kinds = {'float': '<f4', 'double': '<f8', 'uchar': 'u1', 'int': '<i4'}
    fields = [(l.split()[2], kinds[l.split()[1]]) for l in lines if l.startswith('property')]
    if 'format ascii 1.0' in lines:
        table = np.fromstring(body, sep=' ', count=count * len(fields)).reshape(count, len(fields))
        points = {name: table[:, i] for i, (name, _) in enumerate(fields)}
    else:
        points = np.frombuffer(body, np.dtype(fields), count)
    return (np.stack([points[a] for a in 'xyz'], 1),
            np.stack([points[c] for c in ('red', 'green', 'blue')], 1))


def view_clouds(folder):
    """[(name, points, colors)] of one captured run."""
    clouds = []
    listing = os.path.join(folder, 'clouds.tsv')
    if os.path.exists(listing):
        for line in open(listing).read().splitlines():
            name, count, title = line.split('\t')
            raw, n = open(os.path.join(folder, name), 'rb').read(), int(count)
            clouds.append((title, np.frombuffer(raw, '<f4', 3 * n).reshape(-1, 3),
                           np.frombuffer(raw, 'u1', 3 * n, 12 * n).reshape(-1, 3)))
    for path in sorted(glob.glob(os.path.join(folder, '*.ply'))):
        clouds.append((os.path.basename(path), *ply_cloud(path)))
    clean = []
    for title, xyz, rgb in clouds:
        good = np.isfinite(xyz).all(axis=1)
        if good.any():
            clean.append((title, xyz[good], rgb[good]))
    return clean


def write_captures(captures):
    """Copies the captured windows and 3D views; {example: {'windows', 'scene'}}."""
    out = os.path.join(DOCS, 'assets', 'captures')
    scenes = os.path.join(DOCS, 'assets', 'demos', 'scenes')
    os.makedirs(out)
    os.makedirs(scenes)
    found, rng = {}, np.random.default_rng(0)
    for folder in sorted(glob.glob(os.path.join(captures, '*')) + glob.glob(os.path.join(STATIC, '*'))):
        run = os.path.basename(folder)
        example = run[:5]
        entry = found.setdefault(example, {'windows': [], 'views': []})
        listing = os.path.join(folder, 'windows.tsv')
        listed = open(listing).read().splitlines() if os.path.exists(listing) else []
        for line in listed:
            number, title = line.split('\t', 1)
            image = cv2.imread(os.path.join(folder, number + '.png'))
            if image is None or min(image.shape[:2]) < 8 or image.max() == 0:
                continue                      # a window with only sliders, or empty
            name = f'{run}_{number}.webp'
            write_webp(os.path.join(out, name), image, 88)
            size = write_small(os.path.join(out, name.replace('.webp', '_small.webp')), image,
                               1200 if len(listed) == 1 else 640)   # alone, it takes the whole column
            entry['windows'].append((name, title, *size))
        option = run.rpartition('_')[2] if example == '15_09' else ''
        name, name_es = VIEWS_15_09.get(option, ('', ''))
        view = {'name': name, 'name_es': name_es, 'clouds': []}
        clouds = view_clouds(folder)
        total = sum(len(c[1]) for c in clouds)
        for i, (title, xyz, rgb) in enumerate(clouds):
            if total > MAX_POINTS:
                pick = rng.choice(len(xyz), max(1, len(xyz) * MAX_POINTS // total), replace=False)
                xyz, rgb = xyz[pick], rgb[pick]
            name = f'{run}_{i}.bin'
            with open(os.path.join(scenes, name), 'wb') as f:
                f.write(xyz.astype('<f4').tobytes() + rgb.astype('u1').tobytes())
            view['clouds'].append({'file': 'scenes/' + name, 'count': len(xyz), 'name': title,
                                   'name_es': translate(title, 'es')})
        if clouds:
            entry['views'].append(view)
    # 15_07 has no visualizer: the cloud it writes and reads back
    lines = open(os.path.join(ROOT, 'data', 'pcl_data', 'random_points.pcd')).read().split('\n')
    xyz = np.array([l.split() for l in lines[lines.index('DATA ascii') + 1:] if l], float)
    with open(os.path.join(scenes, 'random_points.bin'), 'wb') as f:
        f.write(xyz.astype('<f4').tobytes() + np.tile([255, 48, 71], (len(xyz), 1)).astype('u1').tobytes())
    found.setdefault('15_07', {'windows': [], 'views': []})['views'] = [{'name': '', 'clouds': [
        {'file': 'scenes/random_points.bin', 'count': len(xyz), 'name': 'random_points.pcd'}]}]
    for example, entry in found.items():
        if entry['views']:
            with open(os.path.join(scenes, example + '.json'), 'w') as f:
                json.dump({'up': [0, -1, 0], 'view': [0.3, -0.3, -1], 'views': entry['views']}, f)
    return found


def gallery(windows, lang):
    windows = [(name, translate(title, lang), w, h) for name, title, w, h in windows]
    figures = ''.join(
        f'<figure style="--ratio:{w / h:.3f}"><a href="{{assets}}captures/{name}">'
        f'<img src="{{assets}}captures/{name.replace(".webp", "_small.webp")}" '
        f'width="{w}" height="{h}" loading="lazy" alt="{html.escape(title)}"></a>'
        f'<figcaption>{html.escape(title)}</figcaption></figure>'
        for name, title, w, h in windows)
    return f'<div class="cv-gallery">{figures}</div>'


def build_docs(captures):
    if os.path.exists(DOCS):
        shutil.rmtree(DOCS)
    write_assets()
    write_demo_data()
    if captures:
        CAPTURED.update(write_captures(captures))
    else:
        print('No captures: the pages go without the windows of the examples (see --captures)')
    for lang in LANGS:
        dst = os.path.join(DOCS, lang)
        os.makedirs(dst)
        placed, own = [], translations.pages(lang)
        for name in sorted({*translations.pages(translations.ORIGINAL), *own}):
            source = translations.path_of(lang if name in own else translations.ORIGINAL, name)
            text = translations.without_mark(translations.read(source))
            if name == 'README.md':
                out, page = home(text, lang), 'index.md'
            else:
                out, page = adapt(text, lang, name), name
            if lang == translations.TRANSLATION and name in own:
                out = translations.with_notice(out, name, original_url(name))
            with open(os.path.join(dst, page), 'w', encoding='utf-8') as f:
                f.write(out)
            placed += re.findall(r'data-demo="(?!scene)([^"]+)"', out)
        # An example renumbered in the guides would lose its demo in silence. The
        # guides in Spanish may be behind, and that does not stop the website
        if sorted(placed) != sorted(DEMOS.values()):
            message = (f'guides/{lang}: demos placed {sorted(placed)}, '
                       f'expected {sorted(DEMOS.values())}')
            if lang == translations.ORIGINAL:
                raise SystemExit(message)
            print(message)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split('\n\n')[0].strip())
    parser.add_argument('--serve', action='store_true', help='serve the site on localhost:8000')
    parser.add_argument('--captures', metavar='DIR',
                        help='windows and clouds saved by tools/ci/run_examples.py --capture')
    parser.add_argument('--docs-only', action='store_true', help='write _build/docs and stop')
    parser.add_argument('--preview', metavar='DIR',
                        help='build into DIR with links to .html files, to open the site '
                             'from any static host or folder')
    args = parser.parse_args()
    config = os.path.join(HERE, 'mkdocs.yml')
    if args.preview:
        global PAGE_SUFFIX
        PAGE_SUFFIX = '.html'
        # Next to mkdocs.yml, since the paths of a config are relative to its
        # own folder; removed once the build is done.
        config = os.path.join(HERE, '_preview.yml')
        with open(config, 'w') as f:
            f.write(f'INHERIT: mkdocs.yml\nuse_directory_urls: false\n'
                    f'site_dir: {os.path.abspath(args.preview)}\n')
    build_docs(args.captures)
    if args.docs_only:
        return 0
    cmd = [sys.executable, '-m', 'mkdocs', 'serve' if args.serve else 'build', '-f', config]
    if args.preview:
        try:
            return subprocess.call(cmd + ['--strict'])
        finally:
            os.remove(config)
    if not args.serve:
        cmd.append('--strict')
    return subprocess.call(cmd)


if __name__ == '__main__':
    sys.exit(main())
