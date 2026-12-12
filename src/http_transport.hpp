// SPDX-FileCopyrightText: 2026 LexianDEV
// SPDX-License-Identifier: MIT
#pragma once

#include <atomic>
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
                      std::atomic_bool* cancel = nullptr);
};

} // namespace openai_object
