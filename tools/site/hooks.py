"""MkDocs hooks: the order of the pages, the hyphens of the code in the text, and
a search and a 404 per language.

MkDocs orders the pages by file name, which suits the chapters (02_, 03_...)
but would leave the installation after the last one: it goes right after the
home page.

A browser ends a line after any hyphen, which would leave the dashes of --focal on
one line and its name on the next. The pieces of code with a hyphen are kept whole.

The search plugin writes one index with the pages of every language, so that a
search in Spanish would also find the English pages. It is split in two, and
overrides/main.html tells the Spanish pages where theirs is. The Spanish search
does not mind the accents either: see search_es.js. And neither of them minds
the plurals or the namespace of a function: see search_plurals.js and
search_names.js.

GitHub Pages has a single 404.html for the whole site, so it is the English one,
and it sends whoever was in the Spanish pages to es/404.html, which then puts
back the address that failed.
"""

import glob
import html
import json
import os
import re
from urllib.parse import urlparse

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


LISTING_OR_CODE = re.compile(r'<pre\b.*?</pre>|(?<=<code>)[^<]*-[^<]*(?=</code>)', re.S)
LONGEST = 30                   # characters that fit in a line of a phone


def keep_whole(match):
    """Keeps a word of code in one line or, if it does not fit, its dashes and its name, or its arrow."""
    word = match.group()
    if len(html.unescape(word)) <= LONGEST:
        return f'<span class="cv-whole">{word}</span>'
    return re.sub(r'^--?\w+|\w+-&gt;', r'<span class="cv-whole">\g<0></span>', word)


def on_page_content(content, page, config, files):
    return LISTING_OR_CODE.sub(
        lambda m: m.group() if m.group().startswith('<pre') else re.sub(r'\S*-\S+', keep_whole, m.group()),
        content)


not_found = {}


def on_post_template(output, template_name, config):
    if template_name != '404.html':
        return output
    lang = config.theme['language']
    root = urlparse(config.site_url).path                      # /computer-vision/
    # The language selector: to the home page, not to the last page of the menu
    output = re.sub(r'href="[^"]*"(?= hreflang="(\w+)")',
                    lambda m: f'href="{root}{"" if m.group(1) == "en" else m.group(1) + "/"}"', output)
    if lang == 'en':
        script = (f'if (location.pathname.startsWith("{root}es/")) '
                  f'location.replace("{root}es/404.html#" + location.pathname)')
    else:
        script = (f'if (location.hash.startsWith("#{root}es/")) '
                  'history.replaceState(null, "", location.hash.slice(1))')
    not_found[lang] = output.replace('<head>', f'<head><script>{script}</script>', 1)
    if lang == 'es':
        os.makedirs(os.path.join(config.site_dir, 'es'), exist_ok=True)
        with open(os.path.join(config.site_dir, 'es', '404.html'), 'w', encoding='utf-8') as f:
            f.write(not_found['es'])
    return not_found['en']                   # the Spanish build comes after the English one


def extend(path, before=None, after=None):
    """Adds one of the scripts next to this file to one of Material."""
    with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), before or after), encoding='utf-8') as f:
        ours = f.read()
    with open(path, encoding='utf-8') as f:
        theirs = f.read()
    if ours in theirs:                       # MkDocs ends a build once per language
        return
    with open(path, 'w', encoding='utf-8') as f:
        f.write(ours + theirs if before else theirs + '\n' + ours)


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
    scripts = os.path.join(config.site_dir, 'assets', 'javascripts')
    worker, = glob.glob(os.path.join(scripts, 'workers', 'search.*.min.js'))
    extend(worker, before='search_names.js')
    extend(worker, after='search_plurals.js')
    extend(os.path.join(scripts, 'lunr', 'min', 'lunr.es.min.js'), after='search_es.js')
    for lang, folder in (('en', ''), ('es', 'es')):
        out = os.path.join(config.site_dir, folder, 'search')
        os.makedirs(out, exist_ok=True)
        with open(os.path.join(out, 'search_index.json'), 'w', encoding='utf-8') as f:
            json.dump({'config': {**index['config'], 'lang': [lang]}, 'docs': pages[lang]}, f,
                      ensure_ascii=False, separators=(',', ':'))
