"""Fail CI if either language or the script types drift from the bridge."""
from pathlib import Path
import re


def read(name):
    return (Path(__file__).resolve().parents[1] / name).read_text(encoding='utf-8')


def same(label, actual, expected):
    if actual != expected:
        raise SystemExit(f'{label}: missing {expected - actual}, unexpected {actual - expected}')


exports = read('src/Bridge.cpp').split(' exports{', 1)[1].split('};', 1)[0]
methods = set(re.findall(r'"(\w+)"', exports))
events = set(re.findall(r'"([\w:]+Event)"', read('src/Events.h')))
if not events or not methods:
    raise SystemExit('Empty event or method list')
same('types', set(re.findall(r'^        (\w+)\(', read('types/pier-lse-export.d.ts'), re.M)), methods)
for lang in ['en', 'zh']:
    api = read(f'docs/{lang}/api.md')
    catalog = read(f'docs/{lang}/events.md')
    same(f'{lang} API', set(re.findall(r'^\| `(\w+)\(', api, re.M)), methods)
    same(f'{lang} events', set(re.findall(r'`([\w:]+Event)`', catalog)), events)
print(f'{len(methods)} methods and {len(events)} event IDs covered in both languages')
