#pragma once
#include <string>
#include <functional>
#include <atomic>
namespace openai_object { struct HttpResponse{int status=0;std::string body,error;}; class HttpTransport { public: HttpResponse post(const std::string& url,const std::string& bearer,const std::string& body,std::atomic_bool* cancel=nullptr); }; }
