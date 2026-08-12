#!/usr/bin/env python3
"""Fail the build if the product version drifts between the places that expose it.

Sources of truth checked:
  VERSION                 - single line, e.g. 1.0.0
  src/main.h              - OPENAI_OBJECT_VERSION
  Ext.rc                  - IDST_COMMENT string shown in Fusion's object info
  LICENSE.md              - license/product version header
"""
import pathlib
import re
import sys

root = pathlib.Path(__file__).resolve().parent.parent
version = (root / 'VERSION').read_text().strip()
if not re.fullmatch(r'\d+\.\d+\.\d+', version):
    raise SystemExit('VERSION must be MAJOR.MINOR.PATCH, got %r' % version)

errors = []


def need(path, needle, label):
    text = (root / path).read_text(encoding='utf-8', errors='replace')
    if needle not in text:
        errors.append('%s: %s does not mention version %s (expected %r)' % (path, label, version, needle))


need('src/main.h', '#define OPENAI_OBJECT_VERSION "%s"' % version, 'OPENAI_OBJECT_VERSION')
need('Ext.rc', 'OpenAI Object v%s' % version, 'IDST_COMMENT')
need('LICENSE.md', version, 'license text')

if errors:
    print('Version consistency check FAILED:')
    for e in errors:
        print('  - ' + e)
    sys.exit(1)
print('PASS: version %s consistent across VERSION, src/main.h, Ext.rc, LICENSE.md' % version)
