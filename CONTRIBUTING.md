# Contributing to OpenAI Object

Thanks for your interest in improving OpenAI Object. Bug reports, fixes,
documentation improvements and new features are all welcome.

## Reporting issues

Open an issue at <https://github.com/Lexian-droid/OpenAI-Object/issues>. For a
bug, include your Fusion 2.5 build, the OpenAI Object version, what you
expected, what happened, and a minimal event sheet or `.mfa` if you can. Never
include your OpenAI API key.

## Building

See [README.md](README.md#build-and-tests). In short, on Debian/Ubuntu:

```bash
sudo apt-get install mingw-w64 make g++ python3 git
```

```bash
make && make mfx-all
```

`make` runs the static checks and native tests. `make mfx-all` downloads the
Clickteam Extension SDK into `sdk/` (see [README.md](README.md#clickteam-extension-sdk))
and builds the editor and Run_Only extensions.

## Pull requests

- Keep changes focused; one topic per pull request.
- Run `make && make mfx-all` before opening the pull request. CI runs the same
  build and checks.
- Add or update native tests in `tests/test_core.cpp` for logic changes in
  `src/openai_core.cpp`.
- Update `help/` when you add or change an action, condition or expression.
- Do not commit the Clickteam SDK (`sdk/`), build outputs or API keys.

## Licence

OpenAI Object is released under the [MIT License](LICENSE). By submitting a
contribution you agree that it is licensed under the same terms.
