# OpenAI Object — itch.io product description (v1.0.2)

Paste into itch.io's rich-text description editor. Headings, bold and lists map
directly to itch's formatting toolbar.

---

# OpenAI Object

**A free, open-source extension for Clickteam Fusion 2.5 that puts the OpenAI Responses API in your event editor.**

OpenAI Object lets your Fusion 2.5 game or application talk to OpenAI models directly from events — no external helper process, and no frozen frame while you wait. Drop the object into a frame, set your API key, send a prompt, and react to the reply with ordinary Fusion conditions and expressions.

## Built on the OpenAI Responses API

The extension uses OpenAI's **Responses API**. Actions let you set the model, instructions, reasoning effort (for reasoning models) and a maximum output token count. When you need a request field those actions don't cover, **Send raw JSON** sends a request body you write yourself.

Set a **custom base URL** if you route requests through your own backend or a compatible proxy. It must be an HTTPS address; the extension adds `/responses` to it.

## Asynchronous and non-blocking

Every request runs on a background thread. Your frame keeps rendering, your animations keep playing, and your input keeps responding while the model works. Results are handed back on the Fusion thread and surface as triggered conditions:

- **On response started**
- **On response completed**
- **On response failed**
- **On tool call**

## AI responses in your events

Read the generated text with a single expression. You also get the response ID, the status, an error message when a request fails, and the complete raw JSON body if you want to dig into anything the other expressions don't expose.

## Tool calling driven by Fusion events

Declare function tools with a name, a description, and a JSON schema, then let the model call into logic you implement in Fusion:

- Read the requested tool name and its call ID
- Read arguments as text, whole numbers, or booleans, including nested fields via dotted paths like `target.name`
- Answer with **Submit tool result**, and the response continues automatically with your result matched to the model's `call_id`

## Structured outputs

Supply a JSON schema and the extension builds a strict `json_schema` response format for you. The model returns JSON matching your shape, and a dedicated expression hands it back unaltered so you can parse it straight into your own data. Your schema must follow OpenAI's strict-mode rules (for example, `additionalProperties: false` and every property listed as required).

## Conversation history that just works

Multi-turn context is handled automatically and is on by default. **Send text** adds your message to the history and each completed response adds the reply, so the next request already knows the conversation.

You stay in control:

- Turn history on or off (turning it off also clears it)
- Clear it
- Limit how many messages are kept (oldest are dropped first)
- Inspect it with a message-count expression and a full history-JSON expression

## Token usage

Read the input and output token counts of the last response, so you can display costs, budget requests, or log usage.

## Also included

- Fixed 32x32 editor object with its own icon and frame-editor image
- Markdown help for every action, condition, and expression
- An example `.mfa` project
- Automated tests of request building and response parsing, run on every build

## Free and open source

OpenAI Object is free and open-source software, released under the MIT License. Use it in commercial and non-commercial projects, modify it, and share it. The full source code, issue tracker and releases are on GitHub: <https://github.com/Lexian-droid/OpenAI-Object>

## Honest scope for v1.0.2

- **No streaming.** The complete response arrives at once on **On response completed**; there is no token-by-token output.
- **No image input.**
- **Long requests time out.** A request fails if OpenAI takes longer than about 30 seconds to respond, which slow reasoning models can exceed.
- **Cancel can't stop the model.** **Cancel** only takes effect once the response has started downloading, and a cancelled request is reported through **On response failed**.
- **One tool call per turn.** If the model asks for several tools in a single turn, the expressions only show the last one and the response can't continue, so design your tools for one call at a time.
- **Number arguments are whole numbers.** Decimal tool arguments are rounded toward zero.
- **History is kept in memory only.** It isn't saved to disk or shared between objects, the limit counts messages rather than tokens, tool-call turns aren't stored, and **Send raw JSON** doesn't use it.
- **Invalid schemas are ignored silently.** If the JSON schema you supply isn't valid JSON, structured output is simply not applied.

## Requirements

- Clickteam Fusion 2.5
- Windows applications only: it is a 32-bit Windows extension and does not work in HTML5, Android, iOS or macOS exports
- An OpenAI API key — usage is billed to your own OpenAI account

*By LexianDEV. Not affiliated with OpenAI or Clickteam.*
