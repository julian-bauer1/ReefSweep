#!/usr/bin/env python3
"""Ensure the offline architecture page is navigable and anchored in the repository."""
from html.parser import HTMLParser
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
page = root / 'docs/ARCHITECTURE_CURRENT.html'
source = page.read_text(encoding='utf-8')
readme = (root / 'README.md').read_text(encoding='utf-8')
arch = (root / 'docs/ARCHITECTURE.md').read_text(encoding='utf-8')

class PageParser(HTMLParser):
    def __init__(self):
        super().__init__()
        self.ids = []
        self.local_links = []
        self.external_assets = []
    def handle_starttag(self, tag, attrs):
        d = dict(attrs)
        if 'id' in d:
            self.ids.append(d['id'])
        if tag == 'a' and 'href' in d:
            self.local_links.append(d['href'])
        if tag in ('script', 'link', 'img'):
            for field in ('src', 'href'):
                if field in d and d[field].startswith(('http:', 'https:')):
                    self.external_assets.append(d[field])

p = PageParser()
p.feed(source)
assert len(p.ids) == len(set(p.ids)), 'duplicate DOM ids'
assert not p.external_assets, 'architecture must work offline without external assets'
for tab in ('overview', 'modules', 'flows', 'api', 'quality'):
    assert tab in p.ids, f'missing tab: {tab}'
for href in p.local_links:
    if href.startswith('#'):
        assert href[1:] in p.ids
    elif not href.startswith(('https:', 'http:', 'mailto:')):
        assert (page.parent / href).is_file(), f'broken local documentation link: {href}'
for name in ('reef_core', 'reef_app', 'network.cpp', 'reef_demo.dart',
             'ota_release.py', 'motor_factory.cpp', 'Flutter', 'mDNS'):
    assert name in source, f'missing architecture element: {name}'
for link in ('docs/ARCHITECTURE_CURRENT.html', 'ARCHITECTURE_CURRENT.html'):
    assert link in (readme if link.startswith('docs/') else arch)
version = re.search(r'#define REEF_FIRMWARE_VERSION "([^"]+)"',
    (root / 'include/reef/version.h').read_text(encoding='utf-8')).group(1)
assert f'Firmware {version}' in source, 'architecture snapshot version stale'
print('PASS: offline architecture navigation, links, code-path mapping and release labeling')
