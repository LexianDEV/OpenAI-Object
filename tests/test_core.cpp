#include "openai_core.hpp"
#include <cassert>
#include <iostream>
using namespace openai_object;
int main() {
 Settings s; s.model="test";
 auto j=build_text_request(s,"hello"); assert(j["model"]=="test" && j["input"][0]["content"]=="hello");
 json item; item["type"]="function_call"; item["name"]="lookup"; item["call_id"]="c1"; item["arguments"]="{\"x\":2}";
 json r; r["output"]=json::array({item}); auto t=parse_tool_calls(r); assert(t.size()==1 && t[0].call_id=="c1");
 json a; a["user"]["profile"]["age"]=42; assert(dotted_int(a,"user.profile.age")==42);
 auto c=build_tool_continuation("r1",{{"c1","{\"ok\":true}"}},true); assert(c["input"][0]["type"]=="function_call_output");
 std::string sse="event: response.output_text.delta\ndata: {\"delta\":\"Hi\"}\n\n"; SseParser p; int n=0;
 p.feed(sse.data(),sse.size(),[&](auto e,auto d){assert(e=="response.output_text.delta");assert(d.find("Hi")!=std::string::npos);n++;}); assert(n==1);
 std::cout<<"PASS: request builder, tool parsing, dotted args, continuation, SSE parser\n";
}
