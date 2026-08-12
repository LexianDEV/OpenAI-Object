# Conversation history

The object keeps multi-turn context for you. It is **enabled by default**.

- **Send text** appends the user turn before the request is sent.
- A completed response appends the assistant turn.

So a second **Send text** already knows what was said before, with no bookkeeping
in your events.

## Controls

| Action | Effect |
|---|---|
| Set conversation history enabled | `0` turns it off (every request is a fresh conversation), `1` turns it back on. |
| Clear conversation history | Empties the stored conversation. |
| Set conversation history limit | `0` = unlimited; any other value keeps a sliding window of the most recent messages. |

## Inspecting

- `HistoryCount( "OpenAI Object" )` — number of stored messages
- `HistoryJson$( "OpenAI Object" )` — the stored conversation as JSON

## How it is sent

With history on, the whole conversation is sent as `input[]` and
`previous_response_id` is deliberately omitted, so turns are not replayed twice.
With history off, each request stands alone.

## Scope

History lives in memory on the runtime object. It is not written to disk, does not
survive an application restart, and is not shared between two OpenAI Objects in the
same frame. The limit counts messages, not tokens. Tool-call turns are not stored;
`Send raw JSON` bypasses history entirely.
