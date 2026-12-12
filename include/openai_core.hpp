// SPDX-FileCopyrightText: 2026 LexianDEV
// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "../vendor/json.hpp"

namespace openai_object {

using json = nlohmann::json;

struct ToolDefinition {
    std::string name;
    std::string description;
    json parameters = json::object();
};

struct ToolCall {
    std::string call_id;
    std::string name;
    std::string arguments;
};

struct Usage {
    int input_tokens = 0;
    int output_tokens = 0;
    int total_tokens = 0;
};

struct Settings {
    std::string api_key;
    std::string base_url = "https://api.openai.com/v1";
    std::string model = "gpt-4.1-mini";
    std::string instructions;
    std::string reasoning_effort;
    int max_output_tokens = 0;
    std::vector<ToolDefinition> tools;
    bool web_search = false;

    // This is the value of Responses API text.format. A null value disables it.
    json response_format;
};

// One stored turn of automatic conversation history.
struct HistoryMessage {
    std::string role;     // "user" or "assistant"
    std::string content;
};

std::string auth_key(const std::string& explicit_key);

// When history is non-empty it becomes the whole input[] array, so the model
// sees prior turns. The caller is expected to have already appended the new
// user turn. When history is empty the request carries just `text` as a single
// user message, which is the original stateless behaviour.
json build_text_request(const Settings&, const std::string&, const std::string& previous = "",
                        const std::vector<HistoryMessage>& history = {});
json build_raw_request(const Settings&, const std::string& raw);
json build_tool_continuation(
    const Settings& settings,
    const std::string& previous,
    const std::vector<std::pair<std::string, std::string>>& results,
    bool json_results = false);
std::vector<ToolCall> parse_tool_calls(const json& response);

// Extract the assistant's generated text from a Responses API response.
//
// The top-level "output_text" field is a convenience property synthesised by
// the official OpenAI SDKs. It does NOT exist in the raw HTTP JSON. Over the
// wire the text lives in:
//   output[] -> {type:"message"} -> content[] -> {type:"output_text"} -> text
// Reading response["output_text"] therefore always yielded an empty string.
// Reasoning models also emit {type:"reasoning"} items ahead of the message,
// which must be skipped.
std::string parse_output_text(const json& response);
Usage parse_usage(const json& response);
const json* dotted(const json&, const std::string& path);
std::string dotted_string(const json&, const std::string& path);
double dotted_number(const json&, const std::string& path, double fallback = 0);
int dotted_int(const json&, const std::string& path, int fallback = 0);
bool dotted_bool(const json&, const std::string& path, bool fallback = false);

// Framing helper retained for tests and future transport work. The current
// WinHTTP request path is deliberately non-streaming (see LIMITATIONS.md).
class SseParser {
public:
    using Callback = std::function<void(const std::string&, const std::string&)>;

    void feed(const char*, size_t, const Callback&);
    void finish(const Callback&);

private:
    void line(const std::string&, const Callback&);
    std::string buffer_;
    std::string event_;
    std::string data_;
};

} // namespace openai_object
