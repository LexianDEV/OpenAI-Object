# OpenAI Object

**Version 1.0.0** — an extension for Clickteam Fusion 2.5 by **LexianDEV**
Official product page: <https://lexiandev.itch.io/openai-object>
Source code: <https://github.com/Lexian-droid/OpenAI-Object>

OpenAI Object is free and open-source software, released under the
[MIT License](License.md).

OpenAI Object lets a Fusion 2.5 application talk to the OpenAI **Responses API**
directly from the event editor. Requests run on a background worker thread, so the
frame never freezes while waiting for a model. Completed results are delivered back
on the Fusion thread as ordinary conditions you can react to in events.

## Installing

1. Copy the package's `Extensions` and `Data` folders into your Clickteam
   Fusion 2.5 installation folder (for a default install this is
   `C:\Program Files (x86)\Clickteam Fusion 2.5`). This puts the editor
   extension at `Extensions\Unicode\OpenAI.mfx` and the runtime extension
   used by built applications at `Data\Runtime\Unicode\OpenAI.mfx`.
2. Restart Fusion.
3. Insert the object into a frame via **Insert Object → OpenAI Object**.

The object is a fixed 32x32 editor icon. It draws nothing at runtime and has no
visual output of its own; it is a service object.

## Quick start

1. **Set API key** to your OpenAI key.
2. *(optional)* **Set model**, **Set instructions**, **Set base URL**.
3. **Send text** with your prompt.
4. On **Response completed**, read `ResponseText$( "OpenAI Object" )`.
5. On **Response failed**, read `ErrorMessage$( "OpenAI Object" )`.

## Help contents

- [Actions](Actions.md)
- [Conditions](Conditions.md)
- [Expressions](Expressions.md)
- [Tool calling](Tool-Calling.md)
- [Structured output](Structured-Output.md)
- [Conversation history](Conversation-History.md)
- [Limitations](Limitations.md)
- [License (MIT)](License.md)
- [Third-party notices](Third-Party-Notices.md)

## Security note

Do not hard-code your API key into a distributed application if you can avoid it:
anything shipped inside an EXE can be extracted. Prefer loading the key at runtime
from a file, an environment variable, or your own backend proxy set through
**Set base URL**.
