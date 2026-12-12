// SPDX-FileCopyrightText: 2026 LexianDEV
// SPDX-License-Identifier: MIT
#include "common.h"
#include "http_transport.hpp"
#include "openai_core.hpp"
#include <algorithm>
#include <atomic>
#include <cstring>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>

using namespace openai_object;

extern "C" {

enum class EventKind { Started, Completed, Failed, ToolCall };
// Each event remembers the cancel generation of the request that produced it,
// so HandleRunObject can drop events of requests cancelled after they were
// queued. A ToolCall event also carries its own call, so that with several
// calls in one turn each "On tool call" sees its own name, id and arguments.
struct Event { EventKind kind; std::string text; unsigned epoch; ToolCall call; };
struct State {
    Settings settings;
    // Cancel generation. A request captures it when sent; Cancel increments
    // it, which marks every request sent before the Cancel as abandoned.
    std::atomic<unsigned> cancel_epoch{0};
    std::mutex mutex;
    std::deque<Event> events;
    std::string response_id, status, error, error_code, raw_json, response_text;
    std::string structured_response_json;
    std::string tool_name, tool_call_id, tool_arguments;
    std::string previous_response_id;
    // Automatic conversation history. Enabled by default so a developer gets
    // multi-turn memory without wiring anything up; ActEnableHistory turns it
    // off for stateless one-shot requests.
    bool history_enabled = true;
    int history_limit = 0;  // 0 = unlimited
    std::vector<HistoryMessage> history;
    Usage usage;
    json tool_arguments_json = json::object();
    std::vector<ToolCall> outstanding;
    std::vector<std::pair<std::string, std::string>> submitted_results;
    // Backing store for expression return values that are computed rather than
    // stored (e.g. dotted lookups). Returning c_str() of a temporary would hand
    // Fusion a dangling pointer.
    std::string expression_scratch;
};

static std::shared_ptr<State> state(LPRDATA object) {
    return *static_cast<std::shared_ptr<State>*>(object->state);
}
static std::string parameter_string(LPRDATA object) {
    LPCTSTR value = reinterpret_cast<LPCTSTR>(CNC_GetStringParameter(object));
    return value == nullptr ? std::string() : std::string(value);
}
static void trim_history(State& s) {
    // Keep the most recent messages. Trimming from the front drops the oldest
    // turns first, which is what a sliding conversation window should do.
    if (s.history_limit > 0 && static_cast<int>(s.history.size()) > s.history_limit) {
        s.history.erase(s.history.begin(),
                        s.history.begin() + (s.history.size() - s.history_limit));
    }
}

static void queue_event(State& s, EventKind kind, unsigned epoch, const std::string& text = {}) {
    std::lock_guard<std::mutex> lock(s.mutex);
    s.events.push_back({kind, text, epoch, {}});
}
static void perform_request(const std::shared_ptr<State>& s, json request) {
    const unsigned epoch = s->cancel_epoch.load();
    std::thread([s, epoch, request = std::move(request)]() {
        // True once Cancel has been used after this request was sent. The
        // blocking WinHTTP call itself cannot be interrupted safely, so a
        // cancelled request is abandoned instead: its result is discarded and
        // it fires no further conditions.
        auto cancelled = [&]() { return s->cancel_epoch.load() != epoch; };
        if (cancelled()) return;
        queue_event(*s, EventKind::Started, epoch);
        try {
            HttpTransport transport;
            HttpResponse result = transport.post(s->settings.base_url + "/responses",
                auth_key(s->settings.api_key), request.dump(), cancelled);
            std::lock_guard<std::mutex> lock(s->mutex);
            if (cancelled()) return;
            s->raw_json = result.body;
            if (result.status < 200 || result.status >= 300) {
                s->status = "failed";
                s->error = result.error.empty() ? result.body : result.error;
                s->error_code = std::to_string(result.status);
                s->events.push_back({EventKind::Failed, s->error, epoch, {}});
                return;
            }
            json response = json::parse(result.body);
            s->response_id = response.value("id", "");
            s->status = response.value("status", "completed");
            s->response_text = parse_output_text(response);
            // Record the assistant turn so the next request carries it back.
            if (s->history_enabled && !s->response_text.empty()) {
                s->history.push_back({"assistant", s->response_text});
                trim_history(*s);
            }
            s->structured_response_json = s->response_text;
            s->usage = parse_usage(response);
            s->outstanding = parse_tool_calls(response);
            s->submitted_results.clear();
            // The tool expressions are set from each event on the Fusion
            // thread (HandleRunObject), not here, so that every "On tool call"
            // sees its own call rather than the last one.
            for (const ToolCall& call : s->outstanding) {
                s->events.push_back({EventKind::ToolCall, call.call_id, epoch, call});
            }
            s->events.push_back({EventKind::Completed, {}, epoch, {}});
        } catch (const std::exception& exception) {
            std::lock_guard<std::mutex> lock(s->mutex);
            if (cancelled()) return;
            s->status = "failed";
            s->error = exception.what();
            s->events.push_back({EventKind::Failed, s->error, epoch, {}});
        }
    }).detach();
}

short WINAPI CreateRunObject(LPRDATA object, LPEDATA, fpcob) {
    object->state = new std::shared_ptr<State>(std::make_shared<State>());
    return 0;
}
short WINAPI DestroyRunObject(LPRDATA object, long) {
    auto shared = static_cast<std::shared_ptr<State>*>(object->state);
    // Abandon any request still running; its thread holds its own reference
    // to the state and discards its result.
    if (shared != nullptr) { ++(*shared)->cancel_epoch; delete shared; }
    return 0;
}
ushort WINAPI GetRunObjectDataSize(fprh, LPEDATA) { return sizeof(RUNDATA); }
short WINAPI HandleRunObject(LPRDATA object) {
    auto s = state(object);
    std::deque<Event> events;
    { std::lock_guard<std::mutex> lock(s->mutex); events.swap(s->events); }
    for (const Event& current : events) {
        if (current.epoch != s->cancel_epoch.load()) continue;  // cancelled
        if (current.kind == EventKind::ToolCall) {
            s->tool_call_id = current.call.call_id;
            s->tool_name = current.call.name;
            s->tool_arguments = current.call.arguments;
            try { s->tool_arguments_json = json::parse(current.call.arguments); }
            catch (...) { s->tool_arguments_json = json::object(); }
        }
        int condition = -1;
        if (current.kind == EventKind::Started) condition = CND_RESPONSE_STARTED;
        if (current.kind == EventKind::Completed) condition = CND_RESPONSE_COMPLETED;
        if (current.kind == EventKind::Failed) condition = CND_RESPONSE_FAILED;
        if (current.kind == EventKind::ToolCall) condition = CND_TOOL_CALL;
        if (condition >= 0) callRunTimeFunction(object, RFUNCTION_GENERATEEVENT, condition, 0);
    }
    return 0;
}
short WINAPI DisplayRunObject(LPRDATA) { return 0; }
short WINAPI PauseRunObject(LPRDATA) { return 0; }
short WINAPI ContinueRunObject(LPRDATA) { return 0; }

short WINAPI ActSetKey(LPRDATA o, long, long) { state(o)->settings.api_key = parameter_string(o); return 0; }
short WINAPI ActSetBase(LPRDATA o, long, long) { state(o)->settings.base_url = parameter_string(o); return 0; }
short WINAPI ActSetModel(LPRDATA o, long, long) { state(o)->settings.model = parameter_string(o); return 0; }
short WINAPI ActSetInstructions(LPRDATA o, long, long) { state(o)->settings.instructions = parameter_string(o); return 0; }
short WINAPI ActSetReasoning(LPRDATA o, long, long) { state(o)->settings.reasoning_effort = parameter_string(o); return 0; }
short WINAPI ActSetMaxTokens(LPRDATA o, long p, long) { state(o)->settings.max_output_tokens = static_cast<int>(p); return 0; }
// Abandons every request sent before this action: nothing more fires for
// them, their results are discarded, and pending tool calls are dropped.
short WINAPI ActCancel(LPRDATA o, long, long) {
    auto s = state(o);
    std::lock_guard<std::mutex> lock(s->mutex);
    ++s->cancel_epoch;
    s->outstanding.clear();
    s->submitted_results.clear();
    return 0;
}
short WINAPI ActSetResponseSchema(LPRDATA o, long, long) {
    auto s = state(o);
    try {
        json schema = json::parse(parameter_string(o));
        s->settings.response_format = json{
            {"type", "json_schema"},
            {"name", "response"},
            {"strict", true},
            {"schema", schema}
        };
    } catch (...) {
        s->settings.response_format = nullptr;
    }
    return 0;
}
short WINAPI ActEnableStructured(LPRDATA o, long p, long) {
    auto s = state(o);
    if (p == 0) {
        s->settings.response_format = nullptr;
    }
    return 0;
}
short WINAPI ActSendText(LPRDATA o, long, long) {
    auto s = state(o);
    std::string text = parameter_string(o);
    if (s->history_enabled) {
        s->history.push_back({"user", text});
        trim_history(*s);
    }
    // With history on, input[] carries the whole conversation, so
    // previous_response_id is deliberately not also sent: doing both would
    // replay the earlier turns twice (server-side state plus our copy).
    const std::string& previous = s->history_enabled ? std::string() : s->previous_response_id;
    perform_request(s, build_text_request(s->settings, text, previous,
                                         s->history_enabled ? s->history : std::vector<HistoryMessage>{}));
    return 0;
}
short WINAPI ActEnableHistory(LPRDATA o, long p, long) {
    auto s = state(o);
    s->history_enabled = p != 0;
    // Disabling means "behave like a brand new conversation" per the spec, so
    // drop what we stored rather than leaving it to leak back in if re-enabled.
    if (!s->history_enabled) {
        s->history.clear();
    }
    return 0;
}
short WINAPI ActClearHistory(LPRDATA o, long, long) {
    auto s = state(o);
    s->history.clear();
    s->previous_response_id.clear();
    return 0;
}
short WINAPI ActSetHistoryLimit(LPRDATA o, long p, long) {
    auto s = state(o);
    s->history_limit = p < 0 ? 0 : static_cast<int>(p);
    trim_history(*s);
    return 0;
}
short WINAPI ActSendRaw(LPRDATA o, long, long) { auto s = state(o); try { perform_request(s, build_raw_request(s->settings, parameter_string(o))); } catch (const std::exception& e) { queue_event(*s, EventKind::Failed, s->cancel_epoch.load(), e.what()); } return 0; }
short WINAPI ActClearTools(LPRDATA o, long, long) { state(o)->settings.tools.clear(); return 0; }
short WINAPI ActAddTool(LPRDATA o, long, long) { auto s = state(o); std::string name = parameter_string(o); std::string description = parameter_string(o); std::string schema = parameter_string(o); ToolDefinition tool{name, description}; try { tool.parameters = json::parse(schema); } catch (...) {} s->settings.tools.push_back(tool); return 0; }
short WINAPI ActRemoveTool(LPRDATA o, long, long) { auto s = state(o); std::string name = parameter_string(o); s->settings.tools.erase(std::remove_if(s->settings.tools.begin(), s->settings.tools.end(), [&](const ToolDefinition& t) { return t.name == name; }), s->settings.tools.end()); return 0; }
short WINAPI ActSubmitTool(LPRDATA o, long, long) {
    auto s = state(o);
    std::string id = parameter_string(o);
    std::string output = parameter_string(o);
    std::vector<std::pair<std::string, std::string>> results;
    std::string response_id;
    {
        // outstanding is filled by the request thread, so guard it.
        std::lock_guard<std::mutex> lock(s->mutex);
        auto it = std::find_if(s->outstanding.begin(), s->outstanding.end(), [&](const ToolCall& call) { return call.call_id == id; });
        if (it == s->outstanding.end()) return 0;
        s->outstanding.erase(it);
        s->submitted_results.push_back({id, output});
        if (!s->outstanding.empty()) return 0;  // wait for the remaining calls
        results.swap(s->submitted_results);
        response_id = s->response_id;
    }
    // Every call from that turn now has a result: continue the response.
    perform_request(s, build_tool_continuation(s->settings, response_id, results, false));
    return 0;
}

// Expression parameters are NOT read with CNC_GetStringParameter. That macro is
// for actions/conditions (RFUNCTION_GETPARAM). Expressions must use
// CNC_GetFirstExpressionParameter / ...Next with an explicit TYPE_*, passing the
// param1 cookie Fusion handed the handler.
// Reference: sdk/Extensions/Template/Main.cpp Expression()/Expression2().
static std::string expression_string_parameter(LPRDATA o, long param1) {
    long value = CNC_GetFirstExpressionParameter(o, param1, TYPE_STRING);
    LPCTSTR text = reinterpret_cast<LPCTSTR>(value);
    return text == nullptr ? std::string() : std::string(text);
}
static long string_expression(LPRDATA o, const std::string& value) { o->rHo.hoFlags |= HOF_STRING; return reinterpret_cast<long>(value.c_str()); }
// For computed strings: park the result in the object's own state first.
static long computed_string_expression(LPRDATA o, std::string value) {
    auto s = state(o);
    s->expression_scratch = std::move(value);
    return string_expression(o, s->expression_scratch);
}
long WINAPI ExpResponseText(LPRDATA o, long) { return string_expression(o, state(o)->response_text); }
long WINAPI ExpResponseId(LPRDATA o, long) { return string_expression(o, state(o)->response_id); }
long WINAPI ExpError(LPRDATA o, long) { return string_expression(o, state(o)->error); }
long WINAPI ExpRaw(LPRDATA o, long) { return string_expression(o, state(o)->raw_json); }
long WINAPI ExpToolName(LPRDATA o, long) { return string_expression(o, state(o)->tool_name); }
long WINAPI ExpToolCallId(LPRDATA o, long) { return string_expression(o, state(o)->tool_call_id); }
long WINAPI ExpToolArguments(LPRDATA o, long) { return string_expression(o, state(o)->tool_arguments); }
long WINAPI ExpToolArgumentString(LPRDATA o, long p) { auto s = state(o); return computed_string_expression(o, dotted_string(s->tool_arguments_json, expression_string_parameter(o, p))); }
// Declared with EXPFLAG_DOUBLE: returns a float, flagged with HOF_FLOAT and
// passed back as its raw bits (sdk/Extensions/Template/Main.cpp Expression3).
long WINAPI ExpToolArgumentNumber(LPRDATA o, long p) {
    float value = static_cast<float>(dotted_number(state(o)->tool_arguments_json, expression_string_parameter(o, p)));
    o->rHo.hoFlags |= HOF_FLOAT;
    long bits = 0;
    std::memcpy(&bits, &value, sizeof bits);
    return bits;
}
long WINAPI ExpToolArgumentInt(LPRDATA o, long p) { return dotted_int(state(o)->tool_arguments_json, expression_string_parameter(o, p)); }
long WINAPI ExpToolArgumentBool(LPRDATA o, long p) { return dotted_bool(state(o)->tool_arguments_json, expression_string_parameter(o, p)) ? 1 : 0; }
long WINAPI ExpUsageInput(LPRDATA o, long) { return state(o)->usage.input_tokens; }
long WINAPI ExpUsageOutput(LPRDATA o, long) { return state(o)->usage.output_tokens; }
long WINAPI ExpStatus(LPRDATA o, long) { return string_expression(o, state(o)->status); }
long WINAPI ExpStructuredJson(LPRDATA o, long) {
    return string_expression(o, state(o)->structured_response_json);
}

long WINAPI ExpHistoryCount(LPRDATA o, long) { return static_cast<long>(state(o)->history.size()); }
long WINAPI ExpHistoryJson(LPRDATA o, long) {
    auto s = state(o);
    json array = json::array();
    for (const HistoryMessage& message : s->history) {
        array.push_back(json{{"role", message.role}, {"content", message.content}});
    }
    return computed_string_expression(o, array.dump());
}

long WINAPI CndEvent(LPRDATA object, long, long) { return (object->rHo.hoFlags & HOF_TRUEEVENT) != 0; }
long (WINAPI *ConditionJumps[])(LPRDATA, long, long) = {
    CndEvent, CndEvent, CndEvent, CndEvent, nullptr
};
short (WINAPI *ActionJumps[])(LPRDATA, long, long) = {
    ActSetKey, ActSetBase, ActSetModel, ActSetInstructions, ActSetReasoning,
    ActSetMaxTokens, ActSendText, ActSendRaw, ActCancel, ActAddTool,
    ActRemoveTool, ActClearTools, ActSubmitTool, ActSetResponseSchema,
    ActEnableStructured, ActEnableHistory, ActClearHistory, ActSetHistoryLimit,
    nullptr
};
long (WINAPI *ExpressionJumps[])(LPRDATA, long) = {
    ExpResponseText, ExpError, ExpResponseId, ExpStatus, ExpRaw, ExpToolName,
    ExpToolCallId, ExpToolArguments, ExpToolArgumentString,
    ExpToolArgumentNumber, ExpToolArgumentInt, ExpToolArgumentBool,
    ExpUsageInput, ExpUsageOutput, ExpStructuredJson,
    ExpHistoryCount, ExpHistoryJson, nullptr
};

} // extern "C"
