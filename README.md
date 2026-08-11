# OpenAI Object for Clickteam Fusion 2.5

OpenAI Object is a 32-bit MFX extension for Clickteam Fusion 2.5. It sends requests to the OpenAI Responses API using a worker thread and delivers completed results through a mutex-protected event queue drained by `HandleRunObject` on the Fusion thread.

## Implemented features

- Responses API text requests and caller-supplied raw JSON (`src/Main.cpp`, `perform_request`).
- API key, base URL, model, instructions, reasoning effort, max output tokens, cancellation.
- Function tools, multiple function calls, matching `call_id` continuation results, dotted argument expressions (`src/openai_core.cpp`).
- Web search preview tool configuration (`Settings::web_search`).
- Structured outputs: **Set response JSON schema** builds Responses API `text.format` with `type: "json_schema"`, `name: "response"`, `strict: true`, and the supplied `schema`; **Enable structured output** keeps that format enabled (`src/Main.cpp`, `ActSetResponseSchema`, `ActEnableStructured`). The **Structured response JSON** expression returns the unmodified `output_text` string (`ExpStructuredJson`).
- Usage expressions for input and output token counts.

## Build and tests

`./build.sh` runs the native pure-logic test binary. The test output currently is:

```text
PASS: structured schema, multiple tools, paired continuations, dotted edge cases, usage, chunked SSE
```

`make mfx` cross-compiles the 32-bit Windows extension with `i686-w64-mingw32-g++`, compiles `Ext.rc` with `windres`, links `OpenAI.def` for the ordinal-correct Fusion exports, and links against WinHTTP. Install `build/OpenAI.mfx` into Fusion's `Extensions` directory. The SDK is expected at `sdk/` for this repository build.

## Continuous integration

`.github/workflows/build.yml` runs on every push, pull request, and manual dispatch. It installs the MinGW-w64 cross toolchain, runs `make` (which compiles *and executes* the native tests), then `make mfx`, and verifies the output is a 32-bit PE DLL containing a `.rsrc` section and every required Fusion SDK export. Any failure fails the workflow and no artifact is produced.

Each successful run uploads a downloadable artifact named **`OpenAI-Fusion-2.5`** containing:

```text
Extensions/OpenAI.mfx   <- copy into Fusion's Extensions folder
README.md
LIMITATIONS.md
OpenAI.def
docs/examples/
```

The workflow is artifact-only: it creates no releases and no tags.

## Security

Set the API key with the action or `OPENAI_API_KEY`. Do not log, commit, or embed keys. The extension does not include a key in its source or test fixtures.

## Verification boundary

No feature has been verified inside a real Fusion/Windows runtime on this machine: there is no Fusion installation and no Windows host. Native tests validate request construction and pure parsing only. A Windows build and PE/export checks are not a substitute for loading the MFX in Fusion.
