#!/usr/bin/env python3
"""
Builds the website of the repository from the lab guides.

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

The logo is drawn by make_logo.py when the site is built; the diaphragm was
chosen among its concepts.

  pip install -r tools/site/requirements.txt
  python3 tools/site/build_site.py            # build into tools/site/_build/site
  python3 tools/site/build_site.py --serve    # and serve it on localhost:8000
"""

import argparse
import os
import re
import shutil
import struct
import subprocess
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
GUIDES = os.path.join(ROOT, 'guides')
BUILD = os.path.join(HERE, '_build')
DOCS = os.path.join(BUILD, 'docs')

REPO_URL = 'https://github.com/jmguerreroh/computer-vision'
BRANCH = 'master'
LANGS = ['en', 'es']

sys.path.insert(0, HERE)
import make_logo  # noqa: E402

TEXT = {
    'en': {
        'chapter': 'Chapter', 'example': 'example', 'examples': 'examples',
        'kicker': 'The code of the book', 'title': 'Computer Vision',
        'lead': 'One folder per chapter, with C++ examples on OpenCV and PCL and the ROS 2 '
                'packages of the last one. Each chapter has a lab guide: how to build and run '
                'every example, what output to expect, how it works and what to try next.',
        'guides': 'Lab guides', 'code': 'Code', 'github': 'See the code on GitHub',
        'start': 'Start with chapter 2', 'demo': 'Try it here',
    },
    'es': {
        'chapter': 'Capítulo', 'example': 'ejemplo', 'examples': 'ejemplos',
        'kicker': 'El código del libro', 'title': 'Computer Vision',
        'lead': 'Una carpeta por capítulo, con ejemplos en C++ sobre OpenCV y PCL y los '
                'paquetes de ROS 2 del último. Cada capítulo tiene su guion de prácticas: cómo '
                'compilar y ejecutar cada ejemplo, qué salida esperar, cómo funciona y qué '
                'probar después.',
        'guides': 'Guiones de prácticas', 'code': 'Código', 'github': 'Ver el código en GitHub',
        'start': 'Empezar por el capítulo 2', 'demo': 'Pruébalo aquí',
    },
}

# The examples with an interactive demo, drawn by theme/demos.js
DEMOS = {'08_02': 'canny', '10_01': 'threshold', '11_01': 'morphology',
         '15_04': 'icp', '15_07': 'head'}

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


def adapt(text, lang, name):
    t = TEXT[lang]
    lines = text.split('\n')
    out = []
    demo = None              # of the example being read, until its first section
    i = 0
    while i < len(lines):
        line = lines[i]
        if demo and line.startswith('### '):
            out.append(f'### {t["demo"]}\n\n<div class="cv-demo" data-demo="{demo}"></div>\n')
            demo = None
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
            demo = DEMOS.get(label)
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
    first = page_url(rows[0][2]) if rows else ''
    front = (f'---\ntemplate: home.html\ntitle: {t["title"]}\nhide:\n  - navigation\n  - toc\n'
             f'hero_kicker: "{t["kicker"]}"\nhero_title: "{t["title"]}"\nhero_lead: "{t["lead"]}"\n'
             f'hero_github: "{t["github"]}"\nhero_start: "{t["start"]}"\nhero_first: "{first}"\n---\n')
    # The index's own title opens the content: the cover already shows the
    # book's, and without a heading of its own MkDocs would repeat it here.
    title = text.split('\n', 1)[0].lstrip('# ').strip()
    body = (f'# {title}\n' + adapt(intro, lang, 'README.md') + '\n\n'
            '<div class="chapter-grid">\n' + '\n'.join(cards) + '\n</div>\n\n'
            + adapt(tail, lang, 'README.md'))
    return front + body


def write_assets():
    assets = os.path.join(DOCS, 'assets')
    os.makedirs(assets, exist_ok=True)
    draw = make_logo.MARKS['aperture']
    with open(os.path.join(assets, 'favicon.svg'), 'w') as f:
        f.write(make_logo.svg(256, 256, draw(make_logo.LIGHT)))
    with open(os.path.join(assets, 'logo-header.svg'), 'w') as f:
        f.write(make_logo.svg(256, 256, draw(make_logo.DARK)))
    with open(os.path.join(assets, 'logo-cover.svg'), 'w') as f:
        f.write(make_logo.svg(256, 256, draw(make_logo.DARK)))
    for name in os.listdir(os.path.join(HERE, 'theme')):
        shutil.copy(os.path.join(HERE, 'theme', name), assets)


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


def write_demo_data():
    """What the demos load: the examples' own images and clouds, from data/."""
    data, out = os.path.join(ROOT, 'data'), os.path.join(DOCS, 'assets', 'demos')
    os.makedirs(out, exist_ok=True)
    for name in ('building_facade.png', 'coins.png'):
        image = Image.open(os.path.join(data, name)).convert('L')
        image = image.resize((image.width // 2, image.height // 2), Image.Resampling.BOX)
        image.save(os.path.join(out, name), optimize=True)
    shutil.copy(os.path.join(data, 'horse.png'), out)
    for name in ('parasaurolophus_source', 'parasaurolophus_target'):
        values = ply_points(os.path.join(data, name + '.ply'))
        with open(os.path.join(out, name + '.bin'), 'wb') as f:
            f.write(struct.pack(f'<{len(values)}f', *values))
    with open(os.path.join(out, 'head.bin'), 'wb') as f:
        f.write(pcd_points(os.path.join(data, 'pcl_data', 'head.pcd')))


def build_docs():
    if os.path.exists(DOCS):
        shutil.rmtree(DOCS)
    for lang in LANGS:
        src, dst = os.path.join(GUIDES, lang), os.path.join(DOCS, lang)
        os.makedirs(dst)
        placed = []
        for name in sorted(os.listdir(src)):
            if not name.endswith('.md'):
                continue
            text = open(os.path.join(src, name), encoding='utf-8').read()
            if name == 'README.md':
                out, page = home(text, lang), 'index.md'
            else:
                out, page = adapt(text, lang, name), name
            with open(os.path.join(dst, page), 'w', encoding='utf-8') as f:
                f.write(out)
            placed += re.findall(r'data-demo="([^"]+)"', out)
        # An example renumbered in the guides would lose its demo in silence
        if sorted(placed) != sorted(DEMOS.values()):
            raise SystemExit(f'guides/{lang}: demos placed {sorted(placed)}, '
                             f'expected {sorted(DEMOS.values())}')
    write_assets()
    write_demo_data()


def main():
    parser = argparse.ArgumentParser(description=__doc__.split('\n\n')[0].strip())
    parser.add_argument('--serve', action='store_true', help='serve the site on localhost:8000')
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
    build_docs()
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
