# Structured output

Structured output constrains the model to emit JSON matching a schema you supply,
so you can parse the result instead of scraping prose.

## Usage

1. **Set response JSON schema** with your schema, for example:

```json
{
  "type": "object",
  "properties": {
    "title": { "type": "string" },
    "difficulty": { "type": "integer" }
  },
  "required": ["title", "difficulty"],
  "additionalProperties": false
}
```

2. **Enable structured output**.
3. **Send text** as usual.
4. On **On response completed**, read `StructuredResponseJson$( "OpenAI Object" )`.

The extension builds the Responses API `text.format` block with
`type: "json_schema"`, `name: "response"`, `strict: true` and your schema.

## Notes

- The schema is passed to the API as given; it is not validated locally. If the
  action is given text that is not valid JSON, the format is not applied.
- `StructuredResponseJson$(` returns the generated text unchanged — no
  pretty-printing and no reinterpretation.
- `ResponseText$(` still returns the same generated text, so either expression can
  be fed to your JSON parser.
