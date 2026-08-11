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

On a Windows-capable environment, `make mfx` uses `i686-w64-mingw32-g++` and WinHTTP. Install `build/OpenAI.mfx` into Fusion's Extensions directory. The SDK is expected at `sdk/` for this repository build.

## Security

Set the API key with the action or `OPENAI_API_KEY`. Do not log, commit, or embed keys. The extension does not include a key in its source or test fixtures.

## Verification boundary

No feature has been verified inside a real Fusion/Windows runtime on this machine: there is no Fusion installation and no Windows host. Native tests validate request construction and pure parsing only. A Windows build and PE/export checks are not a substitute for loading the MFX in Fusion.
