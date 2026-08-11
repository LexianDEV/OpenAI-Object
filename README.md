# OpenAI Object for Clickteam Fusion 2.5

A 32-bit MFX extension using the modern OpenAI **Responses API**. It has a Fusion ABI layer, a request manager/client core, WinHTTP transport (no WinINet), and vendored MIT nlohmann/json (`vendor/json.hpp`). Requests are launched on worker threads; result/event delivery is intended to be drained by `HandleRunObject` on the Fusion thread.

## Build

`./build.sh` runs native pure-logic tests. On a Windows-capable environment, `make mfx` uses `i686-w64-mingw32-g++` and WinHTTP. Install the resulting `build/OpenAI.mfx` into Fusion's Extensions directory. The SDK is expected at `sdk/` for this repository build.

## Usage

Set API key (or leave it blank to use `OPENAI_API_KEY`), base URL, model, instructions, reasoning effort, and max output tokens. Send Text builds `/responses` with `input`; Send Raw JSON submits a caller payload. Expressions expose response/error/text/raw response and tool fields. Never log or commit the key.

### Tool calling

1. Add a function tool JSON definition in the object's tool configuration.
2. Send text and wait for the Tool Call condition.
3. Read Tool Name, Call ID, Arguments; dotted argument accessors accept paths such as `customer.address.city`.
4. Execute the function in Fusion and submit text or JSON output with the matching Call ID. Multiple calls are tracked independently and continuation uses `function_call_output` items with `previous_response_id`.

See `docs/examples/` for event-sheet walkthroughs for chat, tools, structured outputs, conversations, and streaming.

## Tests and limitations

Native tests cover request building, tool-call parsing, dotted extraction, continuation payloads, and SSE framing and are run by `make`. A real MFX cannot be executed here: no Windows/Fusion runtime is installed, and no live OpenAI request is made. Editor resource menus and full Fusion event parameter wiring should be verified in Fusion 2.5. Structured output/image/web-search/streaming core hooks are documented targets; WinHTTP transport is implemented for Windows, while Linux returns an explicit unsupported error.
