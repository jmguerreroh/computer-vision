"""MkDocs hook: puts the installation page right after the home page.

MkDocs orders the pages by file name, which suits the chapters (02_, 03_...)
but would leave the installation after the last one.
"""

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
