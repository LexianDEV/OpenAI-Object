# Expressions

## Response

| Expression | Returns |
|---|---|
| `ResponseText$(` | The generated text of the last completed response. |
| `ErrorMessage$(` | The error text of the last failed request. |
| `ResponseId$(` | The response id returned by the API. |
| `Status$(` | The response status string. |
| `RawJson$(` | The unmodified JSON body returned by the API. |

## Structured output

| Expression | Returns |
|---|---|
| `StructuredResponseJson$(` | The generated text exactly as produced under your JSON schema, ready to feed to a JSON parser. |

## Tool calling

| Expression | Returns |
|---|---|
| `ToolName$(` | Name of the requested function. |
| `ToolCallId$(` | The `call_id` to pass back to **Submit tool result**. |
| `ToolArguments$(` | The full arguments JSON. |
| `ToolArgumentString$(path)` | A string argument. |
| `ToolArgumentNumber(path)` | A numeric argument, decimals included (e.g. `2.75`). |
| `ToolArgumentInt(path)` | An integer argument. |
| `ToolArgumentBool(path)` | A boolean argument as 0 or 1. |

Argument paths accept dotted notation, so `user.name` reads a nested field.

## Usage

| Expression | Returns |
|---|---|
| `InputTokens(` | Input token count of the last response. |
| `OutputTokens(` | Output token count of the last response. |

## Conversation history

| Expression | Returns |
|---|---|
| `HistoryCount(` | Number of stored messages. |
| `HistoryJson$(` | The stored conversation as JSON. |
