"""MkDocs hooks: the order of the pages, and a search index per language.

MkDocs orders the pages by file name, which suits the chapters (02_, 03_...)
but would leave the installation after the last one: it goes right after the
home page.

The search plugin writes one index with the pages of every language, so that a
search in Spanish would also find the English pages. It is split in two, and
overrides/main.html tells the Spanish pages where theirs is. The Spanish search
does not mind the accents either: see search_es.js.
"""

import json
import os
import re

from mkdocs.plugins import event_priority


@event_priority(-200)          # after mkdocs-static-i18n, which rebuilds the menu
def on_nav(nav, config, files):
    items = nav.items
    install = next((i for i in items if i.is_page and i.file.src_uri.endswith('installation.md')), None)
    if install is None:
        return nav
    items.remove(install)
    items.insert(1, install)                 # 0 is the home page
    order = [i for i in items if i.is_page]
    nav.pages[:] = order
    for before, page, after in zip([None] + order, order, order[1:] + [None]):
        page.previous_page, page.next_page = before, after
    return nav


# A formula in the text of the index, as MkDocs leaves it: \(...\) or \[...\]
FORMULA = re.compile(r'\\\(.+?\\\)|\\\[.+?\\\]', re.S)


@event_priority(-200)          # after the search plugin has written its index
def on_post_build(config):
    path = os.path.join(config.site_dir, 'search', 'search_index.json')
    with open(path, encoding='utf-8') as f:
        index = json.load(f)
    if index['config']['lang'] == ['en']:
        return                               # already split
    pages = {'en': [], 'es': []}
    for doc in index['docs']:
        # The class math.js looks for, to draw the formulas of the results too
        doc['text'] = FORMULA.sub(r'<span class="arithmatex">\g<0></span>', doc['text'])
        lang = 'es' if doc['location'].startswith('es/') else 'en'
        doc['location'] = doc['location'].removeprefix('es/')
        pages[lang].append(doc)
    support = os.path.join(config.site_dir, 'assets', 'javascripts', 'lunr', 'min', 'lunr.es.min.js')
    with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'search_es.js'), encoding='utf-8') as f:
        accents = f.read()
    with open(support, 'r+', encoding='utf-8') as f:
        if accents not in f.read():          # MkDocs ends a build once per language
            f.write('\n' + accents)
    for lang, folder in (('en', ''), ('es', 'es')):
        out = os.path.join(config.site_dir, folder, 'search')
        os.makedirs(out, exist_ok=True)
        with open(os.path.join(out, 'search_index.json'), 'w', encoding='utf-8') as f:
            json.dump({'config': {**index['config'], 'lang': [lang]}, 'docs': pages[lang]}, f,
                      ensure_ascii=False, separators=(',', ':'))
