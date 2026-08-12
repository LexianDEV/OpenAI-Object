# Conditions

All conditions belong to the **OpenAI** category.

| Condition | Fires when |
|---|---|
| On response started | A request has been handed to the worker thread. |
| On response completed | A response finished successfully. Read `ResponseText$(`, usage and structured-output expressions here. |
| On response failed | The request failed. Read `ErrorMessage$(`. |
| On tool call | The model asked to call one of your function tools. Read `ToolName$(`, `ToolCallId$(` and the tool-argument expressions, then reply with **Submit tool result**. |

Conditions are triggered events: they fire once, on the Fusion thread, when the
worker's result is drained. It is safe to run any Fusion action from them.

If the model requests several function calls, **On tool call** fires once per call
and each carries its own `ToolCallId$(`.
