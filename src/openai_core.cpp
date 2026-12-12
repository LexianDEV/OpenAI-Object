// SPDX-FileCopyrightText: 2026 LexianDEV
// SPDX-License-Identifier: MIT
#include "openai_core.hpp"

#include <cstdlib>

namespace openai_object {

std::string auth_key(const std::string& explicit_key) {
    if (!explicit_key.empty()) {
        return explicit_key;
    }
    const char* value = std::getenv("OPENAI_API_KEY");
    return value == nullptr ? std::string() : std::string(value);
}

static void add_common(const Settings& settings, json& request) {
    request["model"] = settings.model;
    if (!settings.instructions.empty()) {
        request["instructions"] = settings.instructions;
    }
    if (!settings.reasoning_effort.empty()) {
        request["reasoning"] = json{{"effort", settings.reasoning_effort}};
    }
    if (settings.max_output_tokens > 0) {
        request["max_output_tokens"] = settings.max_output_tokens;
    }
    if (!settings.response_format.is_null()) {
        request["text"] = json{{"format", settings.response_format}};
    }
    if (settings.web_search) {
        request["tools"].push_back(json{{"type", "web_search_preview"}});
    }
    for (const ToolDefinition& tool : settings.tools) {
        request["tools"].push_back(json{
            {"type", "function"},
            {"name", tool.name},
            {"description", tool.description},
            {"parameters", tool.parameters}
        });
    }
}

json build_text_request(const Settings& settings, const std::string& text,
                        const std::string& previous,
                        const std::vector<HistoryMessage>& history) {
    json request;
    add_common(settings, request);
    if (history.empty()) {
        request["input"] = json::array({json{
            {"role", "user"},
            {"content", text}
        }});
    } else {
        // History already contains the new user turn; sending it as the full
        // input[] is what lets the model refer back to earlier messages.
        request["input"] = json::array();
        for (const HistoryMessage& message : history) {
            request["input"].push_back(json{
                {"role", message.role},
                {"content", message.content}
            });
        }
    }
    if (!previous.empty()) {
        request["previous_response_id"] = previous;
    }
    return request;
}

json build_raw_request(const Settings& settings, const std::string& raw) {
    json request = json::parse(raw);
    if (!request.contains("model")) {
        request["model"] = settings.model;
    }
    return request;
}

// A continuation is a NEW Responses API request, not a resumption of the old
// one. "previous_response_id" only links conversation state; it does not carry
// over model, instructions or tools. So the continuation must be built with the
// same common settings as any other request, otherwise the API rejects it with
// "Missing required parameter: 'model'" and the tool round-trip dies.
json build_tool_continuation(
    const Settings& settings,
    const std::string& previous,
    const std::vector<std::pair<std::string, std::string>>& results,
    bool json_results) {
    json request;
    add_common(settings, request);
    request["previous_response_id"] = previous;
    request["input"] = json::array();
    for (const auto& result : results) {
        json output = result.second;
        if (json_results) {
            output = json::parse(result.second);
        }
        request["input"].push_back(json{
            {"type", "function_call_output"},
            {"call_id", result.first},
            {"output", output}
        });
    }
    return request;
}

std::vector<ToolCall> parse_tool_calls(const json& response) {
    std::vector<ToolCall> calls;
    if (!response.contains("output") || !response["output"].is_array()) {
        return calls;
    }
    for (const json& item : response["output"]) {
        if (item.value("type", "") != "function_call") {
            continue;
        }
        calls.push_back({
            item.value("call_id", ""),
            item.value("name", ""),
            item.value("arguments", "")
        });
    }
    return calls;
}

std::string parse_output_text(const json& response) {
    // "output_text" is an SDK-side convenience aggregate, not a wire field.
    // Accept it if a server or proxy ever does send it, but the real source is
    // the output[] array.
    if (response.contains("output_text") && response["output_text"].is_string()) {
        return response["output_text"].get<std::string>();
    }
    if (!response.contains("output") || !response["output"].is_array()) {
        return {};
    }
    std::string text;
    for (const json& item : response["output"]) {
        // Skip reasoning/function_call items; only message items carry text.
        if (item.value("type", "") != "message") {
            continue;
        }
        if (!item.contains("content") || !item["content"].is_array()) {
            continue;
        }
        for (const json& part : item["content"]) {
            // "refusal" parts also live here and are deliberately excluded.
            if (part.value("type", "") != "output_text") {
                continue;
            }
            if (part.contains("text") && part["text"].is_string()) {
                text += part["text"].get<std::string>();
            }
        }
    }
    return text;
}

Usage parse_usage(const json& response) {
    Usage usage;
    if (!response.contains("usage") || !response["usage"].is_object()) {
        return usage;
    }
    const json& value = response["usage"];
    usage.input_tokens = value.value("input_tokens", 0);
    usage.output_tokens = value.value("output_tokens", 0);
    usage.total_tokens = value.value(
        "total_tokens", usage.input_tokens + usage.output_tokens);
    return usage;
}

const json* dotted(const json& value, const std::string& path) {
    const json* current = &value;
    size_t start = 0;
    while (start <= path.size()) {
        size_t end = path.find('.', start);
        std::string key = path.substr(
            start, end == std::string::npos ? path.size() - start : end - start);
        if (!current->is_object() || !current->contains(key)) {
            return nullptr;
        }
        current = &(*current)[key];
        if (end == std::string::npos) {
            break;
        }
        start = end + 1;
    }
    return current;
}

std::string dotted_string(const json& value, const std::string& path) {
    const json* item = dotted(value, path);
    if (item == nullptr) {
        return {};
    }
    return item->is_string() ? item->get<std::string>() : item->dump();
}

double dotted_number(const json& value, const std::string& path, double fallback) {
    const json* item = dotted(value, path);
    return item != nullptr && item->is_number() ? item->get<double>() : fallback;
}

int dotted_int(const json& value, const std::string& path, int fallback) {
    const json* item = dotted(value, path);
    return item != nullptr && item->is_number_integer() ? item->get<int>() : fallback;
}

bool dotted_bool(const json& value, const std::string& path, bool fallback) {
    const json* item = dotted(value, path);
    return item != nullptr && item->is_boolean() ? item->get<bool>() : fallback;
}

void SseParser::line(const std::string& text, const Callback& callback) {
    if (text.empty()) {
        if (!data_.empty()) {
            callback(event_, data_);
        }
        event_.clear();
        data_.clear();
        return;
    }
    if (text[0] == ':') {
        return;
    }
    size_t separator = text.find(':');
    std::string field = separator == std::string::npos ? text : text.substr(0, separator);
    std::string value = separator == std::string::npos ? std::string() : text.substr(separator + 1);
    if (!value.empty() && value[0] == ' ') {
        value.erase(0, 1);
    }
    if (field == "event") {
        event_ = value;
    } else if (field == "data") {
        if (!data_.empty()) {
            data_ += '\n';
        }
        data_ += value;
    }
}

void SseParser::feed(const char* bytes, size_t length, const Callback& callback) {
    buffer_.append(bytes, length);
    size_t newline;
    while ((newline = buffer_.find('\n')) != std::string::npos) {
        std::string text = buffer_.substr(0, newline);
        buffer_.erase(0, newline + 1);
        if (!text.empty() && text.back() == '\r') {
            text.pop_back();
        }
        line(text, callback);
    }
}

void SseParser::finish(const Callback& callback) {
    if (!buffer_.empty()) {
        line(buffer_, callback);
        buffer_.clear();
    }
    line({}, callback);
}

} // namespace openai_object
