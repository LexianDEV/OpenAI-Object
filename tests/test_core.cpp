// SPDX-FileCopyrightText: 2026 LexianDEV
// SPDX-License-Identifier: MIT
#include "openai_core.hpp"

#include <cassert>
#include <iostream>
#include <string>
#include <vector>

using namespace openai_object;

static void test_request_and_structured_output() {
    Settings settings;
    settings.model = "test-model";
    settings.instructions = "be concise";
    settings.response_format = json{
        {"type", "json_schema"},
        {"name", "person"},
        {"strict", true},
        {"schema", json{
            {"type", "object"},
            {"properties", json{{"name", json{{"type", "string"}}}}},
            {"required", json::array({"name"})},
            {"additionalProperties", false}
        }}
    };

    json request = build_text_request(settings, "hello", "resp_previous");
    assert(request["model"] == "test-model");
    assert(request["previous_response_id"] == "resp_previous");
    assert(request["text"]["format"]["type"] == "json_schema");
    assert(request["text"]["format"]["name"] == "person");
    assert(request["text"]["format"]["strict"] == true);
    assert(request["text"]["format"]["schema"]["required"][0] == "name");
}

static void test_output_text_parsing() {
    // Real Responses API wire shape: text lives in output[].content[].text, and
    // there is no top-level "output_text" field. Reasoning items come first for
    // reasoning models and must be skipped.
    json response{
        {"id", "resp_1"},
        {"status", "completed"},
        {"output", json::array({
            json{{"type", "reasoning"}, {"summary", json::array()}},
            json{{"type", "message"}, {"role", "assistant"}, {"content", json::array({
                json{{"type", "output_text"}, {"text", "Hello "}},
                json{{"type", "output_text"}, {"text", "world"}}
            })}}
        })}
    };
    assert(parse_output_text(response) == "Hello world");

    // Refusal parts are not generated text.
    json refusal{{"output", json::array({
        json{{"type", "message"}, {"content", json::array({
            json{{"type", "refusal"}, {"refusal", "no"}}
        })}}
    })}};
    assert(parse_output_text(refusal).empty());

    // Tool-call-only responses carry no text.
    json toolonly{{"output", json::array({
        json{{"type", "function_call"}, {"call_id", "c"}, {"name", "n"}, {"arguments", "{}"}}
    })}};
    assert(parse_output_text(toolonly).empty());

    // A literal output_text field, if ever present, is honoured.
    assert(parse_output_text(json{{"output_text", "direct"}}) == "direct");

    // Malformed / missing shapes must not throw.
    assert(parse_output_text(json::object()).empty());
    assert(parse_output_text(json{{"output", "not-an-array"}}).empty());
    assert(parse_output_text(json{{"output", json::array({json{{"type", "message"}}})}}).empty());
}

static void test_conversation_history() {
    Settings settings;
    settings.model = "test-model";

    // With no history, a request carries the single user turn (old behaviour).
    json stateless = build_text_request(settings, "Hello!");
    assert(stateless["input"].size() == 1);
    assert(stateless["input"][0]["role"] == "user");
    assert(stateless["input"][0]["content"] == "Hello!");
    assert(!stateless.contains("previous_response_id"));

    // With history, the whole conversation goes out, so the model can refer to
    // things said in earlier turns. This is the Alex scenario.
    std::vector<HistoryMessage> history{
        {"user", "Hello!"},
        {"assistant", "Hi there!"},
        {"user", "My name is Alex."},
        {"assistant", "Nice to meet you, Alex."},
        {"user", "What did I tell you my name was?"}
    };
    json conversation = build_text_request(settings, "What did I tell you my name was?", "", history);
    assert(conversation["input"].size() == 5);
    assert(conversation["input"][0]["role"] == "user");
    assert(conversation["input"][1]["role"] == "assistant");
    assert(conversation["input"][2]["content"] == "My name is Alex.");
    assert(conversation["input"][4]["content"] == "What did I tell you my name was?");
    // Settings still apply to a history request.
    assert(conversation["model"] == "test-model");

    // previous_response_id is still honoured when explicitly supplied.
    json linked = build_text_request(settings, "hi", "resp_prev");
    assert(linked["previous_response_id"] == "resp_prev");
}

static void test_multiple_tool_calls_and_continuation() {
    json response{
        {"output", json::array({
            json{{"type", "message"}},
            json{{"type", "function_call"}, {"call_id", "call_a"},
                 {"name", "lookup"}, {"arguments", "{\"id\":1}"}},
            json{{"type", "function_call"}, {"call_id", "call_b"},
                 {"name", "weather"}, {"arguments", "{\"city\":\"Berlin\"}"}}
        })}
    };
    std::vector<ToolCall> calls = parse_tool_calls(response);
    assert(calls.size() == 2);
    assert(calls[0].call_id == "call_a");
    assert(calls[1].call_id == "call_b");

    Settings tool_settings;
    tool_settings.model = "test-model";
    tool_settings.instructions = "be concise";
    tool_settings.tools.push_back(ToolDefinition{"add_number", "adds a number", json::object()});

    json continuation = build_tool_continuation(tool_settings, "resp_123", {
        {calls[0].call_id, "{\"result\":1}"},
        {calls[1].call_id, "{\"temperature\":20}"}
    }, true);
    // A continuation is a fresh request: previous_response_id carries the
    // conversation, but model/instructions/tools must be resent or the API
    // returns "Missing required parameter: 'model'".
    assert(continuation["model"] == "test-model");
    assert(continuation["instructions"] == "be concise");
    assert(continuation["tools"].size() == 1);
    assert(continuation["tools"][0]["name"] == "add_number");
    assert(continuation["previous_response_id"] == "resp_123");
    assert(continuation["input"].size() == 2);
    assert(continuation["input"][0]["call_id"] == "call_a");
    assert(continuation["input"][1]["call_id"] == "call_b");
    assert(continuation["input"][0]["output"]["result"] == 1);
    assert(continuation["input"][1]["output"]["temperature"] == 20);
}

static void test_dotted_edge_cases() {
    json value{
        {"user", json{{"profile", json{{"age", 42}, {"active", true}}}}},
        {"items", json::array({json{{"name", "first"}}})}
    };
    assert(dotted_int(value, "user.profile.age", -1) == 42);
    assert(dotted_bool(value, "user.profile.active", false));
    assert(dotted_string(value, "items") == "[{\"name\":\"first\"}]");
    assert(dotted(value, "user.profile.missing") == nullptr);
    assert(dotted(value, "user.profile.age.child") == nullptr);
    assert(dotted_int(value, "user.profile.active", 7) == 7);
    assert(dotted_number(value, "items.name", 3.5) == 3.5);
    assert(dotted_string(value, "items.0.name").empty());
}

static void test_usage_and_sse_chunks() {
    Usage usage = parse_usage(json{{"usage", json{
        {"input_tokens", 12}, {"output_tokens", 8}, {"total_tokens", 20}
    }}});
    assert(usage.input_tokens == 12);
    assert(usage.output_tokens == 8);
    assert(usage.total_tokens == 20);
    assert(parse_usage(json{{"usage", json{{"input_tokens", 4}, {"output_tokens", 3}}}}).total_tokens == 7);

    const std::string stream =
        ": keep-alive\r\n"
        "event: response.output_text.delta\r\n"
        "data: {\"delta\":\"Hel\"}\r\n\r\n"
        "event: response.output_text.delta\n"
        "data: {\"delta\":\"lo\"}\n\n";
    SseParser parser;
    std::vector<std::string> events;
    std::vector<std::string> data;
    auto callback = [&](const std::string& event, const std::string& payload) {
        events.push_back(event);
        data.push_back(payload);
    };
    for (size_t offset = 0; offset < stream.size();) {
        size_t chunk = (offset % 5) + 1;
        chunk = std::min(chunk, stream.size() - offset);
        parser.feed(stream.data() + offset, chunk, callback);
        offset += chunk;
    }
    parser.finish(callback);
    assert(events.size() == 2);
    assert(events[0] == "response.output_text.delta");
    assert(data[0] == "{\"delta\":\"Hel\"}");
    assert(data[1] == "{\"delta\":\"lo\"}");
}

int main() {
    test_request_and_structured_output();
    test_output_text_parsing();
    test_conversation_history();
    test_multiple_tool_calls_and_continuation();
    test_dotted_edge_cases();
    test_usage_and_sse_chunks();
    std::cout << "PASS: structured schema, output text extraction, conversation history, multiple tools, paired continuations, dotted edge cases, usage, chunked SSE\n";
}
