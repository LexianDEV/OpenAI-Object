#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 LexianDEV
# SPDX-License-Identifier: MIT
"""Print the Markdown release notes for a tag.

The release workflow passes the output to `gh release create --notes-file`.
Kept as a script so the workflow needs no indented heredocs.
Usage: release_notes.py v1.0.0
"""
import sys

tag = sys.argv[1]

BODY = """OpenAI Object {tag} for Clickteam Fusion 2.5, by LexianDEV.

Download `OpenAI-Object-{tag}.zip` below. It contains:

```
OpenAI Object/
|-- Examples/OpenAI/OpenAI.mfa
|-- Extensions/Unicode/OpenAI.mfx
|-- Data/Runtime/Unicode/OpenAI.mfx
`-- Help/*.md
```

Install: copy the `Extensions` and `Data` folders into your Clickteam Fusion 2.5
installation folder and restart Fusion. The example opens from
`Examples/OpenAI/OpenAI.mfa` and the documentation is in `Help/`.

OpenAI Object is free and open-source software, released under the MIT License
(see `Help/License.md`). Third-party notices are in `Help/Third-Party-Notices.md`.
""".format(tag=tag)

sys.stdout.write(BODY)
