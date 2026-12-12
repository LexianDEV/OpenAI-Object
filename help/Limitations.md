# Limitations in v1.0.2

These are the honest boundaries of the current release.

- **No streaming.** Requests are non-blocking but not incremental: the complete
  response is delivered at once on **On response completed**. There is no
  token-by-token output.
- **No image input.** There are no image URL, file, or base64 actions.
- **Long requests time out.** A request fails with "WinHTTP request failed" if
  OpenAI takes longer than about 30 seconds to respond (the Windows default),
  which slow reasoning models can exceed.
- **Cancel can't stop the model.** **Cancel** only takes effect once the
  response has started downloading; a cancelled request is reported through
  **On response failed**.
- **One tool call per turn.** If the model requests several tools in one turn,
  the tool expressions only show the last call, and the response can't continue
  because the other calls can't be answered.
- **Number arguments are whole numbers.** `ToolArgumentNumber(` rounds decimal
  values toward zero, like `ToolArgumentInt(`.
- **HTTPS only.** The base URL must be an `https://` address.
- **Conversation history is in memory only.** Not saved to disk, not shared between
  objects, no token-aware trimming.
- **Schemas are not validated locally.** An invalid JSON schema simply results in
  the structured format not being applied.
- **Refusal content parts** are excluded from the extracted text and are not
  surfaced by a dedicated expression.
- **32-bit only**, matching Clickteam Fusion 2.5's extension ABI.

You are responsible for your OpenAI account usage and charges.
