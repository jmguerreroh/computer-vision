#!/usr/bin/env python3
"""
The libraries and the fonts of the website, served by the site itself.

A reader of the website asks nothing to anybody else: neither the fonts to
Google nor the libraries to a CDN, which some networks block. They are not in
the repository either. build_site.py calls this script, which downloads each
package from npm once, keeps it in _build/vendor, checks that it is the file
expected and copies what the site uses into assets/vendor, licenses included.

To change a version, change it here with its integrity, which is what
https://registry.npmjs.org/<package>/<version> gives as dist.integrity.
"""

import base64
import hashlib
import io
import os
import re
import tarfile
import urllib.request

# Folder in assets/vendor: package, version, integrity and the files the site uses
PACKAGES = {
    'opencv': (                                # the 2D demos
        '@techstark/opencv-js', '4.10.0-release.1',
        'sha512-S4XELidRiQeA0q1s9VQLo540wCxUo24r1O4C+LqZ6llX+sPCXvZCPv3Ice8dEIr0uavyZ8YZeKXSBdDgMXSXjw==',
        r'dist/opencv\.js'),
    'three': (                                 # the 3D demos
        'three', '0.170.0',
        'sha512-FQK+LEpYc0fBD+J8g6oSEyyNzjp+Q7Ks1C568WWaoMRLW+TkNNWmenWeGgJjV105Gd+p/2ql1ZcjYvNiPZBhuQ==',
        r'build/three\.module\.min\.js|examples/jsm/controls/OrbitControls\.js'),
    'katex': (                                 # the formulas
        'katex', '0.19.5',
        'sha512-S25t9vxEtuKec76SkvZRZCef14ft4/fhIqG9ony76PqBg3abLCl48uI0IhljR3kR0MgJ17WiulJ4mOlLha+yBw==',
        r'dist/katex\.min\.css|dist/katex\.mjs|dist/fonts/.*\.woff2'),
    'onnxruntime': (                           # the demo of 18_05
        'onnxruntime-web', '1.31.1',
        'sha512-5GeH+bWQ+HxM10z7erGlsWqryrwMbSvm/1tkIsKTT48g0fI19VXVVC435t4t7VsPdSQeS7NmuZPXrQ73k82URw==',
        r'dist/ort\.wasm\.min\.mjs|dist/ort-wasm-simd-threaded\.(?:mjs|wasm)'),
    'source-sans': (                           # the text
        '@fontsource/source-sans-3', '6.0.2',
        'sha512-M70C/3WVhgNohLki2hMtRuwt+hbnj4luhzoiKrPsQrd3RLtmmt93Tw9DdhD9MXQAGLevJRxIcUkLhBi6EJnXbw==',
        r'(?:300|400|700)(?:-italic)?\.css|files/.*-(?:300|400|700)-(?:normal|italic)\.woff2'),
    'source-code': (                           # the code
        '@fontsource/source-code-pro', '6.0.3',
        'sha512-2alhqfNbmG0I27xx/i5n5ktO6cchqPl5dqdj2WE5g17jaS5e+DqelkAjjwUJ++vvn+ZSERnruG5Ak9NicFOyJg==',
        r'(?:400|700)(?:-italic)?\.css|files/.*-(?:400|700)-(?:normal|italic)\.woff2'),
}
FONTS = ['source-sans', 'source-code']
LICENSE = r'LICENSE(?:\.\w+)?|package\.json'   # the second one names it when there is no first


def matches(content, integrity):
    algorithm, expected = integrity.split('-', 1)
    return base64.b64encode(hashlib.new(algorithm, content).digest()).decode() == expected


def package(name, version, integrity, cache):
    """The bytes of a package of npm, from the cache or downloaded, already checked."""
    base = name.split('/')[-1]
    path = os.path.join(cache, f'{base}-{version}.tgz')
    if os.path.exists(path):
        with open(path, 'rb') as f:
            content = f.read()
        if matches(content, integrity):
            return content
    url = f'https://registry.npmjs.org/{name}/-/{base}-{version}.tgz'
    with urllib.request.urlopen(url, timeout=120) as reply:
        content = reply.read()
    if not matches(content, integrity):
        raise SystemExit(f'{url} is not the file expected: its integrity differs')
    os.makedirs(cache, exist_ok=True)
    with open(path, 'wb') as f:
        f.write(content)
    return content


def install(destination, cache):
    """Writes each library in its folder of destination, and fonts.css with the fonts."""
    for folder, (name, version, integrity, wanted) in PACKAGES.items():
        found = 0
        with tarfile.open(fileobj=io.BytesIO(package(name, version, integrity, cache))) as tar:
            for member in tar:
                inside = member.name.split('/', 1)[-1]        # without package/
                if not member.isfile() or not re.fullmatch(f'{wanted}|{LICENSE}', inside):
                    continue
                path = os.path.join(destination, folder, *inside.split('/'))
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, 'wb') as f:
                    f.write(tar.extractfile(member).read())
                found += re.fullmatch(wanted, inside) is not None
        if not found:
            raise SystemExit(f'{name} {version} has none of the files of the site')
    with open(os.path.join(destination, 'fonts.css'), 'w') as css:
        for folder in FONTS:
            for name in sorted(os.listdir(os.path.join(destination, folder))):
                if not name.endswith('.css'):
                    continue
                path = os.path.join(destination, folder, name)
                with open(path) as f:
                    css.write(f.read().replace('url(./', f'url({folder}/'))
                os.remove(path)
