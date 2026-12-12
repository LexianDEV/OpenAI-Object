# Actions

All actions belong to the **OpenAI** category in the event editor.

## Configuration

| Action | Parameters | Notes |
|---|---|---|
| Set API key | text | Sent as `Authorization: Bearer <key>`. |
| Set base URL | text | Defaults to the OpenAI API endpoint. Point this at a compatible proxy if you route requests through your own backend. |
| Set model | text | For example `gpt-4.1-mini`. |
| Set instructions | text | System-level instructions applied to the request. |
| Set reasoning effort | text | For reasoning-capable models. |
| Set max output tokens | number | Upper bound on generated tokens. |

## Requests

| Action | Parameters | Notes |
|---|---|---|
| Send text | text | Sends a prompt. With conversation history enabled the user turn is appended automatically. |
| Send raw JSON | text | Sends a caller-built Responses API request body verbatim. Bypasses conversation history. |
| Cancel current request | — | Abandons every request in progress: no further conditions fire for it, its result is discarded, and unanswered tool calls are dropped. Takes effect immediately. |

## Function tools

| Action | Parameters |
|---|---|
| Add function tool | name, description, parameters JSON schema |
| Remove function tool | name |
| Clear function tools | — |
| Submit tool result | tool call ID, tool result |

**Submit tool result** continues the response: the result is matched back to the
model's `call_id` and the conversation proceeds.

## Structured output

| Action | Parameters |
|---|---|
| Set response JSON schema | JSON schema text |
| Enable structured output | — |

## Conversation history

| Action | Parameters |
|---|---|
| Set conversation history enabled | 0 = off, 1 = on |
| Clear conversation history | — |
| Set conversation history limit | max stored messages (0 = unlimited) |
