# Limitations in v1.0.3

These are the honest boundaries of the current release.

- **No streaming.** Requests are non-blocking but not incremental: the complete
  response is delivered at once on **On response completed**. There is no
  token-by-token output.
- **No image input.** There are no image URL, file, or base64 actions.
- **Requests time out after 10 minutes** if OpenAI hasn't responded by then.
- **HTTPS only.** The base URL must be an `https://` address.
- **Conversation history is in memory only.** Not saved to disk, not shared between
  objects, no token-aware trimming.
- **Schemas are not validated locally.** An invalid JSON schema simply results in
  the structured format not being applied.
- **Refusal content parts** are excluded from the extracted text and are not
  surfaced by a dedicated expression.
- **32-bit only**, matching Clickteam Fusion 2.5's extension ABI.

You are responsible for your OpenAI account usage and charges.
