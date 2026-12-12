# Tool calling

Tool calling lets the model invoke logic you implement in Fusion events.

## 1. Declare a tool

**Add function tool** with:

- name: `get_player_health`
- description: `Returns the player's current health.`
- parameters JSON schema:

```json
{ "type": "object", "properties": {}, "additionalProperties": false }
```

Tools persist until **Remove function tool** or **Clear function tools**.

## 2. Send a prompt

**Send text**: `How much health does the player have left?`

## 3. Handle the call

On **On tool call**:

- compare `ToolName$( "OpenAI Object" )` to decide which tool ran
- read arguments with `ToolArgumentString$(`, `ToolArgumentNumber(`,
  `ToolArgumentInt(`, `ToolArgumentBool(`, or the whole payload with
  `ToolArguments$(`
- store `ToolCallId$( "OpenAI Object" )`

## 4. Return the result

**Submit tool result** with that call ID and your result text. The response
continues from there and finishes with **On response completed**.

## Multiple calls

If the model requests several tools in one turn, **On tool call** fires once per
call, and during each event the tool expressions (`ToolName$(`, `ToolCallId$(`,
the argument expressions) describe that call. Submit each result with its own call
ID; the extension matches results back to calls by `call_id`, and the response
continues once every call from that turn has a result.

## Nested arguments

Given arguments `{"target":{"id":7,"name":"Boss"}}`:

- `ToolArgumentInt( "OpenAI Object", "target.id" )` → `7`
- `ToolArgumentString$( "OpenAI Object", "target.name" )` → `Boss`
