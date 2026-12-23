"""Check the LL manifests, lip recipe and release metadata before publishing."""
import json
import os
from pathlib import Path
import tomllib

root = Path(__file__).resolve().parents[1]


def read(path):
    return (root / path).read_text(encoding='utf-8')


def require(condition, label):
    if not condition:
        raise SystemExit(f'Release metadata mismatch: {label}')


lip = tomllib.loads(read('lip.toml'))
version = lip['version']
name = lip['info']['name']
require(lip['format'] == 4 and lip['id'] == 'github.com/Redstone-Circuit-Communication/' + name, 'lip ID')
require(not os.getenv('RELEASE_TAG') or os.environ['RELEASE_TAG'] == 'v' + version, 'release tag vs lip.toml')
require(list(lip['variants']) == [''], 'expected only default variant')
variants = lip['variants']['']
require(sorted(v['side'] for v in variants) == ['client', 'server'], 'one package per side')
versions = {version}
for variant in variants:
    side = variant['side']
    require(variant['platform'] == 'win-x64', 'target')
    asset, = variant['assets']
    archive = f'{name}-{side}-windows-x64.zip'
    require(asset['type'] == 'zip' and asset['urls'] == ['https://{{id}}/releases/download/v{{version}}/' + archive], 'asset URL')
    require(asset['place'] == [{'src': f'{name}/', 'dest': f'mods/{name}/'}], 'lip placement')
    require(archive in read('scripts/package.ps1').replace('$Side', side) and archive in read('.github/workflows/release.yml'), 'asset names')

    mod = json.loads(read('manifest.client.json' if side == 'client' else 'manifest.json'))
    require((mod['name'], mod['entry']) == (name, name + '.dll'), 'mod name/entry')
    deps = {d['name']: d['version'] for d in mod['dependencies']}
    ll = mod['extraInfo']['levilamina']
    require(variant['deps'] == {
        'github.com/LiteLDev/LeviLamina': ll,
        'github.com/Redstone-Circuit-Communication/Pier': deps['Pier'],
        'github.com/LiteLDev/LegacyRemoteCall': deps['LegacyRemoteCall'],
    }, 'lip dependencies')
    require((mod['platform'], mod['type'], mod['version']) == (side, 'pier', version), side)
    versions.update([mod['extraInfo']['minecraft' if side == 'client' else 'bds'], ll, *deps.values()])
    require(f'"{ll}"' in read('xmake.lua'), 'LeviLamina SDK')
    require(f"legacyremotecall {deps['LegacyRemoteCall']}" in read('xmake.lua'), 'LegacyRemoteCall build')
    require(f"$version = '{deps['LegacyRemoteCall']}'" in read('scripts/prepare-lrc.ps1'), 'LegacyRemoteCall SDK')

for path, kind in [('manifest.json', 'pier'), ('examples/PierLseDemo/manifest.json', 'lse-quickjs'),
                   ('examples/rust/manifest.json', 'pier')]:
    manifest = json.loads(read(path))
    require((manifest['platform'], manifest['type'], manifest['version']) == ('server', kind, version), path)
    if path != 'manifest.json':
        require({'name': name, 'version': version} in manifest['dependencies'], path + ' dependency')
crate = tomllib.loads(read('examples/rust/Cargo.toml'))['package']
locked = tomllib.loads(read('examples/rust/Cargo.lock'))['package']
require(crate['version'] == version and any(p['name'] == crate['name'] and p['version'] == version for p in locked), 'Rust demo')

notes = read('CHANGELOG.md').split('## [', 1)[1].split('## [', 1)[0]
require(notes.startswith(version + ']'), 'latest changelog section')
guides = [read(p) for p in ('README.md', 'README.zh.md', 'docs/en/install.md', 'docs/zh/install.md')]
for value in versions:
    require(value in notes and all(value in guide for guide in guides), value)
for page in ('install', 'lse', 'pier', 'api'):
    require(f'/blob/v{version}/docs/en/{page}.md' in notes, f'English release guide: {page}')
print(f'{name} v{version}: manifests, lip, build, changelog and install guides agree')
