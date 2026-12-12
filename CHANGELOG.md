# Changelog

## 1.0.3

- Requests no longer fail after 30 seconds: the response timeout is now
  10 minutes, so slow (especially reasoning) models have time to finish.
- **Cancel** now takes effect immediately: the request is abandoned, no further
  conditions fire for it, and its result is discarded. Previously it only took
  effect once the response was downloading and was reported as a failure.
- Several tool calls in one turn now work: each **On tool call** event shows its
  own tool name, call ID and arguments, and the response continues once every
  call has a result. Previously every event showed the last call.
- `ToolArgumentNumber(` now returns decimals (for example `2.75`) instead of
  rounding toward zero.

## 1.0.2

- OpenAI Object is now free and open-source software under the MIT License.
- The Clickteam Fusion Extension SDK is no longer bundled; the build downloads
  it from Clickteam's public repository (`make sdk`).
- Releases are published to GitHub Releases and itch.io by GitHub Actions.
- The release package now includes `Help/License.md` and
  `Help/Third-Party-Notices.md`.
- No changes to the extension's actions, conditions or expressions.
