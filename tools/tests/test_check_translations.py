"""
Tests of tools/check_translations.py: when a translated guide is listed, and
when its page on the website says that it is behind.

    python3 -m unittest discover -s tools/tests
"""

import contextlib
import io
import os
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import check_translations as translations  # noqa: E402

ORIGINAL = """# Chapter 1 · Title

[Versión en español](../es/page.md) · [Guide index](README.md)

<a id="01_01"></a>
## 01_01 · Part

A [link](other.md#x) and an ![image](a.png).

```bash
# not a heading
./01_01_part my_photo.jpg     # your photo
```

| a | b |
|---|---|
| 1 | 2 |
"""
TRANSLATION = """# Capítulo 1 · Título

[English version](../en/page.md) · [Índice de guías](README.md)

<a id="01_01"></a>
## 01_01 · Parte

Un [enlace](other.md#x) y una ![imagen](a.png).

```bash
# no es un título
./01_01_part mi_foto.jpg   # tu foto
```

| a | b |
|---|---|
| 1 | 2 |
"""
PAGE = 'guides/es/page.md'
STALE = 'the original has changed since it was translated'


class TranslationsTest(unittest.TestCase):

    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        patch = mock.patch.object(translations, 'GUIDES', folder.name)
        patch.start()
        self.addCleanup(patch.stop)
        for lang in ('es', 'en'):
            os.mkdir(os.path.join(folder.name, lang))
        self.write('en', ORIGINAL)
        self.write('es', TRANSLATION)
        translations.mark('page.md')

    def write(self, lang, text, name='page.md'):
        with open(translations.path_of(lang, name), 'w', encoding='utf-8') as f:
            f.write(text)

    def read(self, lang='es'):
        return translations.read(translations.path_of(lang, 'page.md'))

    def on_the_site(self):
        """The translated page as the website shows it."""
        return translations.with_notice(translations.without_mark(self.read()),
                                        'page.md', 'https://site/page/')

    def run_main(self, *args):
        """(exit code, output) of the program."""
        out = io.StringIO()
        with mock.patch.object(sys, 'argv', ['check_translations.py', *args]), \
                contextlib.redirect_stdout(out):
            return translations.main(), out.getvalue()

    def test_up_to_date_is_not_listed(self):
        self.assertEqual(translations.report(), [])
        self.assertEqual(self.on_the_site(), TRANSLATION)
        self.assertEqual(self.run_main('--strict')[0], 0)

    def test_a_change_in_the_original_is_said_until_it_is_marked(self):
        self.write('en', ORIGINAL.replace('A [link]', 'Another [link]'))
        self.assertEqual(translations.report(), [(PAGE, STALE)])
        page = self.on_the_site()
        self.assertTrue(page.startswith('# Capítulo 1 · Título\n\n!!! warning "'))
        self.assertIn('](https://site/page/)', page.split('\n')[3])

        code, output = self.run_main('--mark', PAGE)
        self.assertEqual(code, 0)
        self.assertNotIn(STALE, output)
        self.assertEqual(translations.report(), [])
        self.assertEqual(self.on_the_site(), TRANSLATION)
        self.assertEqual(self.read().count('source_digest'), 1)

    def test_only_strict_fails(self):
        self.write('en', ORIGINAL + '\nMore.\n')
        code, output = self.run_main()
        self.assertEqual(code, 0)
        self.assertIn('%s: %s' % (PAGE, STALE), output)
        self.assertEqual(self.run_main('--strict')[0], 1)

    def test_a_translation_without_a_mark_is_listed(self):
        self.write('es', TRANSLATION)
        self.assertEqual(translations.report(), [(PAGE, STALE)])
        self.assertIn('!!! warning', self.on_the_site())

    def test_the_mark_is_the_sha256_of_the_file(self):
        self.write('en', 'abc')
        translations.mark('page.md')
        self.assertTrue(self.read().startswith('<!-- source_digest: ba7816bf8f01 -->\n# Capítulo'))

    def test_a_page_without_translation(self):
        self.write('en', '# New\n', 'new.md')
        self.assertEqual(translations.report(), [('guides/es/new.md', 'not translated')])
        with mock.patch.object(translations, 'NOT_TRANSLATED', {'new.md'}):
            self.assertEqual(translations.report(), [])

    def test_a_page_whose_original_is_the_spanish_one(self):
        self.write('es', TRANSLATION, 'notation.md')
        self.write('en', ORIGINAL, 'notation.md')
        translations.mark('notation.md')
        self.assertEqual(translations.report(), [])
        self.write('es', TRANSLATION + '\nMás.\n', 'notation.md')
        self.assertEqual(translations.report(), [('guides/en/notation.md', STALE)])
        page = translations.with_notice(ORIGINAL, 'notation.md', 'https://site/es/notation/')
        self.assertIn('the original, in Spanish', page)

    def test_a_translation_without_original(self):
        self.write('es', '# Vieja\n', 'old.md')
        self.assertEqual(translations.report(), [('guides/es/old.md', 'its original does not exist')])

    def test_what_a_translation_lost_is_listed(self):
        for old, new, said in (
                ('## 01_01', '### 01_01', 'headings of other levels'),
                ('## 01_01 · Parte\n', '', '1 headings, 2 in the original'),
                ('<a id="01_01"></a>\n', '', 'sections not in both pages: 01_01'),
                ('./01_01_part mi', './01_02_part mi', 'block of code 1 is not the one'),
                ('| 1 | 2 |\n', '', '2 table rows, 3 in the original'),
                ('[enlace](other.md#x)', 'enlace', 'links missing: other.md#x'),
                ('other.md#x', 'other.md#y', 'links missing: other.md#x'),
                ('![imagen](a.png)', 'imagen', 'images missing: a.png')):
            with self.subTest(said):
                self.write('es', TRANSLATION.replace(old, new))
                translations.mark('page.md')
                found = [problem for _, problem in translations.report()]
                self.assertTrue(found and found[0].startswith(said), found)


if __name__ == '__main__':
    unittest.main()
