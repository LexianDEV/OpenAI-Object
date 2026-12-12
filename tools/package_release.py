#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 LexianDEV
# SPDX-License-Identifier: MIT
"""Build the OpenAI Object end-user release archive.

Produces exactly:

    OpenAI Object/
    |-- Examples/OpenAI/OpenAI.mfa
    |-- Extensions/Unicode/OpenAI.mfx
    |-- Data/Runtime/Unicode/OpenAI.mfx
    `-- Help/*.md

Deliberately excluded: README.md, source, build files, tests, CI config, native
test binaries, Clickteam SDK files, and anything else an end user does not need.
Help/ also receives LICENSE (as License.md) and THIRD_PARTY_NOTICES.md.

Usage: package_release.py [output-dir]
"""
import pathlib
import shutil
import sys
import zipfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
VERSION = (ROOT / 'VERSION').read_text().strip()
TOP = 'OpenAI Object'
LEGAL_FILES = {'LICENSE': 'License.md', 'THIRD_PARTY_NOTICES.md': 'Third-Party-Notices.md'}

FORBIDDEN_NAMES = {'README.md', 'Makefile', 'build.sh', 'OpenAI.def', 'resource.h', 'Ext.rc'}
FORBIDDEN_SUFFIXES = {'.cpp', '.hpp', '.h', '.py', '.yml', '.yaml', '.o', '.a', '.def'}


def build(outdir: pathlib.Path) -> pathlib.Path:
    stage = outdir / 'stage'
    if stage.exists():
        shutil.rmtree(stage)
    top = stage / TOP
    (top / 'Examples' / 'OpenAI').mkdir(parents=True)
    (top / 'Extensions' / 'Unicode').mkdir(parents=True)
    (top / 'Data' / 'Runtime' / 'Unicode').mkdir(parents=True)
    (top / 'Help').mkdir(parents=True)

    mfx = ROOT / 'build' / 'OpenAI.mfx'
    runtime_mfx = ROOT / 'Data' / 'Runtime' / 'Unicode' / 'OpenAI.mfx'
    if not mfx.is_file() or not runtime_mfx.is_file():
        raise SystemExit('both MFX files missing - run `make mfx-all` first')
    shutil.copy2(mfx, top / 'Extensions' / 'Unicode' / 'OpenAI.mfx')
    shutil.copy2(runtime_mfx, top / 'Data' / 'Runtime' / 'Unicode' / 'OpenAI.mfx')

    mfa = ROOT / 'examples' / 'OpenAI' / 'OpenAI.mfa'
    if not mfa.is_file():
        raise SystemExit('examples/OpenAI/OpenAI.mfa missing')
    shutil.copy2(mfa, top / 'Examples' / 'OpenAI' / 'OpenAI.mfa')

    helpsrc = sorted((ROOT / 'help').glob('*.md'))
    if not helpsrc:
        raise SystemExit('help/*.md missing')
    for f in helpsrc:
        shutil.copy2(f, top / 'Help' / f.name)

    # The licence and third-party notices are copied from the repository root
    # at package time, so there is a single source for each. The MIT licence
    # and nlohmann/json's licence both require their notices to travel with
    # the compiled extension.
    for src, dest in LEGAL_FILES.items():
        if not (ROOT / src).is_file():
            raise SystemExit(f'{src} missing')
        if (top / 'Help' / dest).exists():
            raise SystemExit(f'help/{dest} would shadow {src}; delete help/{dest}')
        shutil.copy2(ROOT / src, top / 'Help' / dest)

    archive = outdir / f'OpenAI-Object-v{VERSION}.zip'
    if archive.exists():
        archive.unlink()
    with zipfile.ZipFile(archive, 'w', zipfile.ZIP_DEFLATED) as z:
        for path in sorted(p for p in stage.rglob('*') if p.is_file()):
            z.write(path, path.relative_to(stage).as_posix())
    return archive


def verify(archive: pathlib.Path) -> None:
    with zipfile.ZipFile(archive) as z:
        names = sorted(z.namelist())
    errors = []
    required = [
        f'{TOP}/Examples/OpenAI/OpenAI.mfa',
        f'{TOP}/Extensions/Unicode/OpenAI.mfx',
        f'{TOP}/Data/Runtime/Unicode/OpenAI.mfx',
        f'{TOP}/Help/OpenAI-Object.md',
        f'{TOP}/Help/Actions.md',
        f'{TOP}/Help/Conditions.md',
        f'{TOP}/Help/Expressions.md',
        f'{TOP}/Help/License.md',
        f'{TOP}/Help/Third-Party-Notices.md',
    ]
    for r in required:
        if r not in names:
            errors.append(f'missing required entry: {r}')
    for n in names:
        base = n.rsplit('/', 1)[-1]
        if base in FORBIDDEN_NAMES:
            errors.append(f'forbidden file in archive: {n}')
        if pathlib.PurePosixPath(base).suffix in FORBIDDEN_SUFFIXES:
            errors.append(f'development file in archive: {n}')
        if not n.startswith(TOP + '/'):
            errors.append(f'entry outside "{TOP}/": {n}')
        top2 = n.split('/')[1] if n.count('/') >= 1 else ''
        if top2 not in ('Examples', 'Extensions', 'Data', 'Help'):
            errors.append(f'unexpected top-level folder: {n}')
    if any(n.lower().endswith('readme.md') for n in names):
        errors.append('README must not be present in the release archive')

    print(f'Archive: {archive.name}')
    for n in names:
        print('  ' + n)
    if errors:
        print('\nRelease package verification FAILED:')
        for e in errors:
            print('  - ' + e)
        raise SystemExit(1)
    print('\nPASS: release package structure verified (no README, no sources, no CI)')


if __name__ == '__main__':
    out = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / 'dist'
    out.mkdir(parents=True, exist_ok=True)
    verify(build(out))
