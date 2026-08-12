#!/usr/bin/env python3
"""Emit the Gitea release-creation JSON payload for a tag.

Kept as a script so the workflow needs no indented heredocs.
Usage: release_notes.py v1.0.0
"""
import json
import sys

tag = sys.argv[1]

BODY = """OpenAI Object {tag} for Clickteam Fusion 2.5, by LexianDEV.

Official product page: https://lexiandev.itch.io/openai-object

Package contents:

```
OpenAI Object/
|-- Examples/OpenAI/OpenAI.mfa
|-- Extensions/OpenAI.mfx
`-- Help/*.md
```

Install: copy `Extensions/OpenAI.mfx` into Clickteam Fusion 2.5's `Extensions`
folder and restart Fusion. The example opens from `Examples/OpenAI/OpenAI.mfa`
and the full documentation is in `Help/`.

Licensed under the LexianDEV OpenAI Object Proprietary License v1.0 (see
`Help/License.md`). This is not open-source software: you may ship the extension
inside applications you build with Fusion, but the raw extension files may not be
redistributed on their own.
""".format(tag=tag)

json.dump({
    "tag_name": tag,
    "name": "OpenAI Object %s" % tag,
    "body": BODY,
    "draft": False,
    "prerelease": False,
}, sys.stdout)
