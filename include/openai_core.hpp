#pragma once
#include <string>
#include <vector>
#include <map>
#include <functional>
#include <atomic>
#include "../vendor/json.hpp"
namespace openai_object {
using json=nlohmann::json;
struct ToolCall { std::string call_id,name,arguments; };
struct Settings { std::string api_key,base_url="https://api.openai.com/v1",model="gpt-4.1-mini",instructions,reasoning_effort; int max_output_tokens=0; };
std::string auth_key(const std::string& explicit_key);
json build_text_request(const Settings&,const std::string&,const std::string& previous="");
json build_raw_request(const Settings&,const std::string& raw);
json build_tool_continuation(const std::string& previous,const std::vector<std::pair<std::string,std::string>>& results,bool json_results);
std::vector<ToolCall> parse_tool_calls(const json& response);
const json* dotted(const json& value,const std::string& path);
std::string dotted_string(const json&,const std::string&); double dotted_number(const json&,const std::string&,double fallback=0); int dotted_int(const json&,const std::string&,int fallback=0); bool dotted_bool(const json&,const std::string&,bool fallback=false);
class SseParser { std::string buf_,event_,data_; public: using Callback=std::function<void(const std::string&,const std::string&)>; void feed(const char*,size_t,const Callback&); void finish(const Callback&); private: void line(const std::string&,const Callback&); };
}
