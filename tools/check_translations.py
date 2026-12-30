#!/usr/bin/env python3
"""
Lists the guides whose translation has fallen behind the original.

The original of every guide is the English page, guides/en/<page>.md, and its
translation the Spanish page of the same name, guides/es/<page>.md. Only the
pages in SPANISH_FIRST are the other way round. The first line of a translation
holds a digest of the original it was made from:

    <!-- source_digest: 1194213f7565 -->

the first 12 characters of the SHA-256 of the file. It is a comment, so GitHub
does not show it, and it depends on the content only: dates change when the
repository is cloned or a file moves.

An original may change without its translation. That is not an error: this
script lists it, and the website says so below the title of the translated page
until somebody brings it up to date and marks it.

Usage:
    python3 tools/check_translations.py            # list what is behind
    python3 tools/check_translations.py --strict   # and fail if there is any
    python3 tools/check_translations.py --mark guides/es/08_edge_detection.md

Use --mark only after comparing the translation with its original: it says that
somebody has read both, and nothing else in the repository may say it for them.
"""

import argparse
import collections
import hashlib
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GUIDES = os.path.join(ROOT, 'guides')

# Pages whose original is the Spanish one. The notation comes from the appendix of
# the book, whose tools/export_notation.py writes guides/es/notation.md
SPANISH_FIRST = {'notation.md'}

# Pages of the original that are not translated on purpose, such as 'page.md'
NOT_TRANSLATED = set()

# What a block of code writes in the language of its page: the files the reader
# would use instead of those of the example, and a few variables, as the Spanish
# page and the English one have them. Any other difference is listed.
WORDS = {
    'mi_foto': 'my_photo', 'mis_fotos': 'my_photos', 'mi_imagen': 'my_image',
    'mi_silueta': 'my_silhouette', 'mi_textura': 'my_texture', 'mis_formas': 'my_shapes',
    'mi_pagina': 'my_page', 'mi_carpeta': 'my_folder', 'mi_video': 'my_video',
    'mi_nube': 'my_cloud', 'mi_escena': 'my_scene', 'mi_camara': 'my_camera',
    'mis_pares': 'my_pairs', 'mi_par': 'my_pair', 'no_existe': 'no_such_file',
    'foto': 'photo', 'fuente': 'source', 'origen': 'source', 'destino': 'target',
    'referencia': 'reference', 'modelo': 'model', 'escena': 'scene', 'mosaico': 'mosaic',
    'mesa': 'desk', 'otra': 'other', 'otra_nube': 'other_cloud', 'sin_reg': 'no_reg',
    'umbral': 'threshold', 'esquina': 'corner',
    'carpeta': 'folder', 'usuario': 'user', 'versión': 'version',
}

MARK = re.compile(r'\A<!-- source_digest: (\w+) -->\n')

# Below the title of a translated page of the website, in its own language
NOTICE = {
    'en': ('Translation to be updated',
           'The original version of this page has changed since it was translated. If something '
           'does not match, [the original, in Spanish]({url}), prevails.'),
    'es': ('Traducción por actualizar',
           'La versión original de esta página ha cambiado desde que se tradujo. Si algo no '
           'coincide, vale [la original, en inglés]({url}).'),
}


def languages(name):
    """(language of the original, language of the translation) of a page."""
    return ('es', 'en') if name in SPANISH_FIRST else ('en', 'es')


def path_of(lang, name):
    return os.path.join(GUIDES, lang, name)


def read(path):
    with open(path, encoding='utf-8') as f:
        return f.read()


def pages(lang):
    return sorted(n for n in os.listdir(os.path.join(GUIDES, lang)) if n.endswith('.md'))


def digest(text):
    return hashlib.sha256(text.encode('utf-8')).hexdigest()[:12]


def without_mark(text):
    return MARK.sub('', text)


def is_stale(name):
    """Whether the original of a translated page is not the one it was made from."""
    original, translation = languages(name)
    mark = MARK.match(read(path_of(translation, name)))
    return not mark or mark.group(1) != digest(read(path_of(original, name)))


def split_code(text):
    """The lines of a page outside its blocks of code, and the blocks: [(language, lines)]."""
    prose, blocks, fence = [], [], None
    for line in text.split('\n'):
        m = re.match(r'\s*(`{3,}|~{3,})\s*(.*)$', line)
        if fence is None and m:
            fence = m.group(1)
            blocks.append((m.group(2).strip(), []))
        elif fence is None:
            prose.append(line)
        elif m and m.group(1).startswith(fence) and not m.group(2):
            fence = None
        else:
            blocks[-1][1].append(line)
    return prose, blocks


def code(blocks, lang):
    """The blocks without comments or alignment, and with the WORDS in English."""
    out, words = [], WORDS if lang == 'es' else {}
    for language, lines in blocks:
        lines = [re.sub(r'(^|\s)(#|//)(\s.*)?$', '', line) for line in lines]
        lines = [re.sub(r'\w+', lambda m: words.get(m.group(), m.group()), ' '.join(line.split()))
                 for line in lines]
        out.append((language, [line for line in lines if line]))
    return out


def shape(text, lang):
    """What both pages must have alike, whatever their language."""
    prose, blocks = split_code(without_mark(text))
    body = '\n'.join(prose)
    # The link of each page to the other language is the same link
    targets = [(bang, re.sub(r'^\.\./(en|es)/', '../<lang>/', target))
               for bang, target in re.findall(r'(!?)\[[^\]]*\]\(([^)\s]+)[^)]*\)', body)]
    return {
        'headings': [m.group(1) for m in re.finditer(r'^(#{1,6}) ', body, re.M)],
        'anchors': re.findall(r'<a id="([^"]+)"></a>', body),
        'code': code(blocks, lang),
        'table rows': len(re.findall(r'^\s*\|', body, re.M)),
        'links': collections.Counter(target for bang, target in targets if not bang),
        'images': collections.Counter(target for bang, target in targets if bang),
    }


def compare(name):
    """What the translation of a page does not have like its original."""
    a, b = (shape(read(path_of(lang, name)), lang) for lang in languages(name))
    found = []
    if a['headings'] != b['headings']:
        if len(a['headings']) != len(b['headings']):
            found.append('%d headings, %d in the original' % (len(b['headings']), len(a['headings'])))
        else:
            found.append('headings of other levels than in the original')
    if a['anchors'] != b['anchors']:
        differ = sorted(set(a['anchors']) ^ set(b['anchors']))
        found.append('sections not in both pages: ' + ', '.join(differ) if differ
                     else 'sections in another order than in the original')
    if len(a['code']) != len(b['code']):
        found.append('%d blocks of code, %d in the original' % (len(b['code']), len(a['code'])))
    else:
        for n, (x, y) in enumerate(zip(a['code'], b['code']), 1):
            if x != y:
                line = next((v for u, v in zip(x[1], y[1]) if u != v), '')
                found.append('block of code %d is not the one of the original%s'
                             % (n, ': ' + line if line else ''))
    if a['table rows'] != b['table rows']:
        found.append('%d table rows, %d in the original' % (b['table rows'], a['table rows']))
    for what in ('links', 'images'):
        for few, many, where in ((b, a, 'missing'), (a, b, 'not in the original')):
            differ = sorted((many[what] - few[what]).elements())
            if differ:
                found.append('%s %s: %s' % (what, where, ', '.join(differ)))
    return found


def check(name):
    """What there is to say about the translation of one page."""
    original, translation = languages(name)
    if not os.path.exists(path_of(original, name)):
        return ['its original does not exist']
    if not os.path.exists(path_of(translation, name)):
        return [] if name in NOT_TRANSLATED else ['not translated']
    found = compare(name)
    if is_stale(name):
        found.insert(0, 'the original has changed since it was translated')
    return found


def report():
    """[(translated page, what there is to say about it)] of all the guides."""
    return [('guides/%s/%s' % (languages(name)[1], name), problem)
            for name in sorted({*pages('en'), *pages('es')}) for problem in check(name)]


def print_report(found):
    if not found:
        print('OK: every translated guide is up to date with its original.')
        return
    print('Translations to review, which is not an error (see CONTRIBUTING.md):')
    for page, problem in found:
        print('  %s: %s' % (page, problem))


def mark(name):
    """Says that a translation has been compared with the original of now."""
    original, translation = languages(name)
    path = path_of(translation, name)
    text = '<!-- source_digest: %s -->\n%s' % (digest(read(path_of(original, name))),
                                               without_mark(read(path)))
    with open(path, 'w', encoding='utf-8') as f:
        f.write(text)


def with_notice(text, name, url):
    """A page of the website, with the notice below its title if it is behind."""
    if not is_stale(name):
        return text
    title, message = NOTICE[languages(name)[1]]
    notice = '\n\n!!! warning "%s"\n    %s\n' % (title, message.format(url=url))
    return re.sub(r'^# .*$', lambda m: m.group() + notice, text, count=1, flags=re.M)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split('\n\n')[0].strip())
    parser.add_argument('--strict', action='store_true', help='exit with 1 if anything is listed')
    parser.add_argument('--mark', metavar='PAGE', nargs='+',
                        help='say that these translations match the originals of now; '
                             'only after comparing them')
    args = parser.parse_args()
    if args.mark:
        names = [os.path.basename(page) for page in args.mark]
        for name in names:
            for lang in languages(name):
                if not os.path.exists(path_of(lang, name)):
                    parser.error('guides/%s/%s does not exist' % (lang, name))
        for name in names:
            mark(name)
            print('Marked guides/%s/%s' % (languages(name)[1], name))
    found = report()
    print_report(found)
    return 1 if found and args.strict else 0


if __name__ == '__main__':
    sys.exit(main())
