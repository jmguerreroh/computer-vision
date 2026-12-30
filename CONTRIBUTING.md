# Contributing

Before pushing a change, run the check of the repository. It only reads the sources, so it takes seconds:

```bash
python3 tools/check_repo.py
```

[`tools/ci`](tools/ci/README.md) explains the other checks and how to run them locally.

## The guides and their translation

The guides are the pages of the [website](https://jmguerreroh.github.io/computer-vision/). The original of each one is in English, `guides/en/<page>.md`, and its translation into Spanish has the same name, `guides/es/<page>.md`. The exception is `notation.md`: it comes from the appendix of the book, so its original is the Spanish page, which is generated and not edited here.

**If you change an original, you do not have to touch its translation.** Nothing fails and the website is published. Until somebody updates the translation:

- `check_repo.py` lists it, without counting it as an error;
- its page on the website says, below the title, that the original has changed, with a link to it.

A mistake that is only in the translation is corrected there, and needs nothing else. If what you want to change is what the page says, change the original too: nothing warns that a translation says more than its original.

### Bringing a translation up to date

1. See what is behind:

   ```bash
   python3 tools/check_translations.py
   ```

2. See what has changed in the original since the last time its translation was marked. The first line of the translation, `<!-- source_digest: ... -->`, changes with each mark, so the last commit that changed it is the one to start from:

   ```bash
   git log -1 --format=%h -G'source_digest' -- guides/es/08_edge_detection.md
   git diff <commit> -- guides/en/08_edge_detection.md
   ```

3. Take those changes to the translation. Both pages must have the same headings, sections, code, table rows, links and images; only the comments of the code are translated. If a block of code needs a file name in each language, such as `my_photo.jpg` and `mi_foto.jpg`, add the pair to `WORDS` in `tools/check_translations.py`.

4. Compare both pages and, only then, mark the translation:

   ```bash
   python3 tools/check_translations.py --mark guides/es/08_edge_detection.md
   ```

   The mark says that somebody has read both pages, so never add it from a script or to clear the list. Commit it together with the translation.

A new page starts the same way: write the original, and the translation when there is one. Until then, the Spanish website shows the page in English. A page that is not going to be translated goes in `NOT_TRANSLATED`, in the same script.
