# Limitations

- This machine has no Windows host and no Clickteam Fusion 2.5 installation. MFX loading, editor menus, event parameter wiring, and runtime ABI behavior are therefore **unverified**.
- The WinHTTP transport is non-streaming. It reads the complete response after `WinHttpReceiveResponse`; no `stream: true`, `Accept: text/event-stream`, incremental callback, streamed-text condition, or streamed-text expression is exposed by the extension. `SseParser` remains a tested framing helper only and is not connected to the network transport.
- Image input is not implemented. There are no image URL, file, or base64 actions, and no `input_image` request parts.
- Structured output is implemented only through the JSON-schema action and Responses request builder. The schema is not validated locally against JSON Schema; invalid JSON passed to the action disables the format. The structured expression preserves the generated text exactly as extracted from the response; it does not pretty-print or reinterpret it. `refusal` content parts are excluded from the extracted text and are currently not surfaced by any expression.
- Native tests never contact OpenAI. Live API behavior, credentials, rate limits, and model availability remain unverified.
