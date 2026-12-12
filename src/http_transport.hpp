// SPDX-FileCopyrightText: 2026 LexianDEV
// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <string>

namespace openai_object {

struct HttpResponse {
    int status = 0;
    std::string body;
    std::string error;
};

class HttpTransport {
public:
    HttpResponse post(const std::string& url,
                      const std::string& bearer,
                      const std::string& body,
                      const std::function<bool()>& cancelled = {});
};

} // namespace openai_object
