# structured-output

Create an OpenAI Object. In the Fusion event editor configure the object, then use its actions and conditions:

1. Set API key/base URL/model.
2. Trigger **Send Text** (or the relevant raw JSON action).
3. On **Response Ready**, read the response/text expressions.
4. On **Error**, display the error expression and handle retry/cancel.

See README for tool-call continuation details. A .mfa file cannot be authored without Fusion, so this is an event-sheet recipe rather than a binary example.
