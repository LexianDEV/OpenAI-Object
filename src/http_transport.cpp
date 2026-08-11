#include "http_transport.hpp"
#ifdef _WIN32
#include <windows.h>
#define UNICODE
#define _UNICODE
#include <winhttp.h>
#pragma comment(lib,"winhttp")
namespace openai_object { HttpResponse HttpTransport::post(const std::string& url,const std::string& bearer,const std::string& body,std::atomic_bool* cancel){HttpResponse r;std::wstring wu(url.begin(),url.end()),wb(bearer.begin(),bearer.end()),host(256,L' '),path(2048,L' ');URL_COMPONENTS u={sizeof u};u.lpszHostName=host.data();u.dwHostNameLength=(DWORD)host.size();u.lpszUrlPath=path.data();u.dwUrlPathLength=(DWORD)path.size();if(!WinHttpCrackUrl(wu.c_str(),0,0,&u)){r.error="invalid URL";return r;}HINTERNET s=WinHttpOpen(L"OpenAI-Object/1.0",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,0,0,0);HINTERNET c=s ? WinHttpConnect(s,host.data(),u.nPort,0) : 0;HINTERNET q=c ? WinHttpOpenRequest(c,L"POST",path.data(),0,0,0,WINHTTP_FLAG_SECURE) : 0;std::wstring h=L"Content-Type: application/json\r\nAuthorization: Bearer "+wb;BOOL ok=q&&WinHttpSendRequest(q,h.c_str(),(DWORD)-1,(void*)body.data(),(DWORD)body.size(),(DWORD)body.size(),0)&&WinHttpReceiveResponse(q,0);if(!ok)r.error="WinHTTP request failed";else{DWORD st=0,n=sizeof st;WinHttpQueryHeaders(q,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,0,&st,&n,0);r.status=(int)st;DWORD avail=0;while(WinHttpQueryDataAvailable(q,&avail)&&avail){if(cancel&&cancel->load())break;std::string b(avail,0);DWORD got=0;WinHttpReadData(q,b.data(),avail,&got);r.body.append(b,0,got);}}if(q)WinHttpCloseHandle(q);if(c)WinHttpCloseHandle(c);if(s)WinHttpCloseHandle(s);return r;} }
#else
namespace openai_object {HttpResponse HttpTransport::post(const std::string&,const std::string&,const std::string&,std::atomic_bool*){return {0,"","WinHTTP is only available on Windows"};}}
#endif
