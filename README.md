# OpenAI Object for Clickteam Fusion 2.5

**Version 1.0.2** — published by **LexianDEV**.
Download: [GitHub Releases](https://github.com/Lexian-droid/OpenAI-Object/releases) or
<https://lexiandev.itch.io/openai-object>

OpenAI Object is free and open-source software, released under the
[MIT License](LICENSE). Contributions are welcome; see
[CONTRIBUTING.md](CONTRIBUTING.md).

OpenAI Object is a 32-bit MFX extension for Clickteam Fusion 2.5. It sends requests to the OpenAI Responses API using a worker thread and delivers completed results through a mutex-protected event queue drained by `HandleRunObject` on the Fusion thread.

## Implemented features

- Responses API text requests and caller-supplied raw JSON (`src/Main.cpp`, `perform_request`).
- API key, base URL, model, instructions, reasoning effort, max output tokens, cancellation.
- Function tools, multiple function calls, matching `call_id` continuation results, dotted argument expressions (`src/openai_core.cpp`).
- Web search preview tool configuration (`Settings::web_search`).
- Structured outputs: **Set response JSON schema** builds Responses API `text.format` with `type: "json_schema"`, `name: "response"`, `strict: true`, and the supplied `schema`; **Enable structured output** keeps that format enabled (`src/Main.cpp`, `ActSetResponseSchema`, `ActEnableStructured`). The **Structured response JSON** expression returns the unmodified generated text (`ExpStructuredJson`).
- Generated text is extracted from the wire response by `parse_output_text` (`src/openai_core.cpp`): it walks `output[]`, keeps `type: "message"` items, and concatenates their `content[]` parts of `type: "output_text"`. The top-level `output_text` field is an official-SDK convenience aggregate that does not exist in the raw HTTP JSON, so it cannot be read directly.
- Usage expressions for input and output token counts.
- Automatic conversation history: **Send text** appends the user turn and each completed response appends the assistant turn, so multi-turn context works with no developer bookkeeping. Enabled by default. Controlled by **Set conversation history enabled**, **Clear conversation history**, and **Set conversation history limit** (0 = unlimited, otherwise a sliding window of the most recent messages). Inspect it with `HistoryCount(` and `HistoryJson$(`. With history on, the full conversation is sent as `input[]` and `previous_response_id` is deliberately omitted so turns are not replayed twice; with history off, every request is a fresh conversation.
- Frame-editor object image: `res/EXTIMG.BMP`, exported as `EXO_IMAGE` (resource id 401). Fusion treats this as a *different* resource from `EXO_ICON`: 400 is the New Object icon, 401 is what is blitted for a placed instance. Without 401 (and without a custom `EditorDisplay`) a placed object draws as an empty box.
- Fixed size: the object is locked to 32x32. The SDK mechanism is to *not* export `SetEditSize` (@99) — Fusion only offers working resize handles when that entry point exists (see the Template's commented-out `SetEditSize` and .def line). `GetObjectRect` also re-asserts 32x32 so old MFAs snap back.
- Object icon: `res/EXTICON.BMP`, generated from the supplied PNG by `tools/png_to_bmp.py` into the 32x32x8 BMP that Fusion loads as `EXO_ICON` (resource id 400).

## Build and tests

`./build.sh` runs the native pure-logic test binary. The test output currently is:

```text
PASS: structured schema, output text extraction, conversation history, multiple tools, paired continuations, dotted edge cases, usage, chunked SSE
```

`make mfx` cross-compiles the 32-bit Windows extension with `i686-w64-mingw32-g++`, compiles `Ext.rc` with `windres`, links `OpenAI.def` for the ordinal-correct Fusion exports, and links against WinHTTP. Install `build/OpenAI.mfx` into Fusion's `Extensions\Unicode` directory. `make mfx-all` also builds the Run_Only extension at `Data/Runtime/Unicode/OpenAI.mfx`.

### Clickteam Extension SDK

The MFX build compiles against the headers of the Clickteam Fusion Extension SDK. The SDK belongs to Clickteam and is **not** stored in this repository or covered by its MIT licence. `make sdk` (run automatically by `make mfx`) downloads it from Clickteam's public repository, <https://github.com/ClickteamLLC/windows>, into `sdk/` at the commit pinned in `tools/fetch_sdk.py`, and writes case-corrected alias headers into `build/sdk-include/` (the SDK was written for case-insensitive Windows file systems). Only the SDK headers are used; no SDK library is linked.

To use a different copy, place it in `sdk/` yourself (the script leaves a non-git `sdk/` alone), or set `FUSION_SDK_URL` / `FUSION_SDK_COMMIT`. `make distclean` deletes the downloaded SDK.

Prerequisites on Debian/Ubuntu:

```bash
sudo apt-get install mingw-w64 make g++ python3 git
```

## Action / Condition / Expression registration

Fusion locates the extension's three event-editor menus by **numeric resource id**, not by menu name. The SDK fixes the order (`sdk/Extensions/Template/Resource.h`, `sdk/Extensions/Simple Text/resource.h`):

```text
MN_ACTIONS      20000
MN_CONDITIONS   20001
MN_EXPRESSIONS  20002
```

If `MN_ACTIONS` and `MN_CONDITIONS` are swapped, Fusion shows the conditions under **New Action** and the actions under **New Condition**. Nothing in the C code fails: the `actionsInfos` / `conditionsInfos` tables and the jump tables stay correct and the build succeeds, so the fault is only visible once the MFX is loaded in Fusion.

`tools/check_registration.py` guards this. It runs as part of both `make` and `make mfx` and fails the build if the menu ids drift from the SDK values, if a menu contains items from the wrong category, if a registration table references ids or codes outside its namespace, or if a table's entry count disagrees with the `*_LAST` macro reported through `GetRunObjectInfos`.

## Continuous integration and releases

`.github/workflows/build.yml` runs on every push, pull request, and manual dispatch. It installs the MinGW-w64 cross toolchain, runs `make` (which compiles *and executes* the native tests), fetches the Clickteam SDK with `make sdk`, builds both extensions with `make mfx-all`, and verifies each output is a 32-bit PE DLL with a `.rsrc` section, the required Fusion SDK exports, menus and images. It then builds the release package and uploads it as an artifact named **`OpenAI-Object`**. Any failure fails the workflow.

`.github/workflows/release.yml` runs on version tags (`v*`). It builds from a clean
environment with the same `make` build system, runs the native tests, verifies
the tag matches `VERSION`, validates the built MFX (PE32/i386, `.rsrc`, menus,
export ordinals, `EXO_ICON` + `EXO_IMAGE`), builds the end-user archive with
`make package`, independently re-inspects the archive contents, then publishes
a GitHub release with the zip attached and pushes the same package to itch.io with
[butler](https://itch.io/docs/butler/). Any failing build or check step fails the
job before anything is published.

To publish a release:

```bash
git tag v$(cat VERSION)
```

```bash
git push origin v$(cat VERSION)
```

The GitHub release uses the workflow's built-in `GITHUB_TOKEN`; no secret is needed.

### itch.io publishing (butler)

The release job uploads to `lexiandev/openai-object:fusion-extension` on every
`v*` tag.

The channel name deliberately contains no platform keyword. butler derives the
itch.io platform tag from words like `windows`, `osx`, `linux` or `android` in the
channel name, so a neutral name leaves the upload untagged and itch.io lists it as
**Other** — which is what an editor extension is, not a downloadable Windows game.

Setup, once: create an itch.io API key at <https://itch.io/user/settings/api-keys>
and add it to the repository as the secret **`BUTLER_API_KEY`** (Settings →
Secrets and variables → Actions). If the secret is missing the step logs a notice
and exits 0, so the GitHub release still succeeds (and forks without the secret
still build); it never publishes silently with no credentials.

The workflow pushes the *extracted* package directory rather than the zip, so
itch.io can diff builds and ship only changed bytes, and users still get the same
`OpenAI Object/` layout. `--userversion` is set from `VERSION`, `--if-changed`
avoids empty builds, and `butler status` is printed afterwards so the run log
records what was published.

## Release packaging

`make package` produces `dist/OpenAI-Object-v<VERSION>.zip`:

```text
OpenAI Object/
├── Examples/
│   └── OpenAI/
│       └── OpenAI.mfa
├── Extensions/
│   └── Unicode/
│       └── OpenAI.mfx
├── Data/
│   └── Runtime/
│       └── Unicode/
│           └── OpenAI.mfx
└── Help/
    ├── *.md
    ├── License.md               (copy of LICENSE)
    └── Third-Party-Notices.md   (copy of THIRD_PARTY_NOTICES.md)
```

`tools/package_release.py` builds *and verifies* that structure: it fails if the
README, sources, build files, tests, CI config, or SDK files leak into the archive,
and it copies `LICENSE` and `THIRD_PARTY_NOTICES.md` into `Help/` so the licence
notices ship with the compiled extension.
`help/` holds the end-user Markdown documentation; `docs/itch-description.md` holds
the itch.io store copy.

## Versioning

`VERSION` is the single source of truth. `tools/check_version.py` runs as part of
every build and fails if `VERSION`, `OPENAI_OBJECT_VERSION` in `src/main.h`, the
`IDST_COMMENT` string in `Ext.rc` disagree.

## Security

Set the API key with the action or `OPENAI_API_KEY`. Do not log, commit, or embed keys. The extension does not include a key in its source or test fixtures.

## Verification boundary

No feature has been verified inside a real Fusion/Windows runtime on this machine: there is no Fusion installation and no Windows host. Native tests validate request construction and pure parsing only. A Windows build and PE/export checks are not a substitute for loading the MFX in Fusion.

The reversed Action/Condition menu bug is a concrete example of that gap: the code compiled, linked, exported correctly and passed every automated check, yet presented the wrong categories in the Fusion event editor. It was found only by loading the MFX in a real Fusion 2.5 installation. The menu ids are now verified by decoding the `.rsrc` directory of the built binary, but runtime behaviour (event firing, parameter passing, expression return types) still requires testing in Fusion.

## License

OpenAI Object is released under the [MIT License](LICENSE).
Copyright (c) 2026 LexianDEV.

Third-party components and their licences are listed in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). The Clickteam Fusion Extension
SDK is not part of this repository and is not covered by the MIT License.
OpenAI Object is not affiliated with, endorsed by, or sponsored by OpenAI or
Clickteam.
