# Third-party notices

OpenAI Object is released under the MIT License (see `LICENSE`). It includes or
is built with the following third-party components, which keep their own
licences.

## JSON for Modern C++ (nlohmann/json) 3.11.3

- Source: <https://github.com/nlohmann/json>
- Included as `vendor/json.hpp` (unmodified) and compiled into `OpenAI.mfx`.
- Licence: MIT, reproduced below.

```text
MIT License

Copyright (c) 2013-2022 Niels Lohmann

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## Clickteam Fusion Extension SDK

- Source: <https://github.com/ClickteamLLC/windows>, published by Clickteam.
- **Not included in this repository** and not covered by this project's MIT
  licence. The build downloads it into `sdk/` (`make sdk`, see
  `tools/fetch_sdk.py`). Only its C/C++ headers are used, to compile against
  Fusion's extension interface; no SDK library is linked into `OpenAI.mfx`.
- The SDK is © Clickteam and is used under Clickteam's terms.

## Trademarks

Clickteam and Clickteam Fusion are trademarks of Clickteam. OpenAI is a
trademark of OpenAI. This project is not affiliated with, endorsed by, or
sponsored by either company.
