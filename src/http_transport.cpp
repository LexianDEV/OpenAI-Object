// SPDX-FileCopyrightText: 2026 LexianDEV
// SPDX-License-Identifier: MIT
#include "http_transport.hpp"

#ifdef _WIN32

#define UNICODE
#define _UNICODE
#include <windows.h>
#include <winhttp.h>

#pragma comment(lib, "winhttp")

namespace openai_object {

HttpResponse HttpTransport::post(const std::string& url,
                                 const std::string& bearer,
                                 const std::string& body,
                                 std::atomic_bool* cancel) {
    HttpResponse response;
    std::wstring wide_url(url.begin(), url.end());
    std::wstring wide_bearer(bearer.begin(), bearer.end());
    std::wstring host(256, L' ');
    std::wstring path(2048, L' ');

    URL_COMPONENTS components{sizeof components};
    components.lpszHostName = host.data();
    components.dwHostNameLength = static_cast<DWORD>(host.size());
    components.lpszUrlPath = path.data();
    components.dwUrlPathLength = static_cast<DWORD>(path.size());
    if (!WinHttpCrackUrl(wide_url.c_str(), 0, 0, &components)) {
        response.error = "invalid URL";
        return response;
    }

    HINTERNET session = WinHttpOpen(
        L"OpenAI-Object/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, 0, 0, 0);
    HINTERNET connection = session == nullptr
        ? nullptr
        : WinHttpConnect(session, host.data(), components.nPort, 0);
    HINTERNET request = connection == nullptr
        ? nullptr
        : WinHttpOpenRequest(connection, L"POST", path.data(), 0, 0, 0,
                             WINHTTP_FLAG_SECURE);
    std::wstring headers = L"Content-Type: application/json\r\nAuthorization: Bearer "
        + wide_bearer;
    BOOL sent = request != nullptr
        && WinHttpSendRequest(request, headers.c_str(), static_cast<DWORD>(-1),
                              const_cast<char*>(body.data()),
                              static_cast<DWORD>(body.size()),
                              static_cast<DWORD>(body.size()), 0)
        && WinHttpReceiveResponse(request, nullptr);
    if (!sent) {
        response.error = "WinHTTP request failed";
    } else {
        DWORD status = 0;
        DWORD status_size = sizeof status;
        WinHttpQueryHeaders(request,
                            WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                            nullptr, &status, &status_size, nullptr);
        response.status = static_cast<int>(status);
        DWORD available = 0;
        while (WinHttpQueryDataAvailable(request, &available) && available != 0) {
            if (cancel != nullptr && cancel->load()) {
                break;
            }
            std::string chunk(available, '\0');
            DWORD received = 0;
            if (!WinHttpReadData(request, chunk.data(), available, &received)) {
                response.error = "WinHTTP response read failed";
                break;
            }
            response.body.append(chunk, 0, received);
        }
    }
    if (request != nullptr) WinHttpCloseHandle(request);
    if (connection != nullptr) WinHttpCloseHandle(connection);
    if (session != nullptr) WinHttpCloseHandle(session);
    return response;
}

} // namespace openai_object

#else

namespace openai_object {

HttpResponse HttpTransport::post(const std::string&, const std::string&,
                                 const std::string&, std::atomic_bool*) {
    return {0, "", "WinHTTP is only available on Windows"};
}

} // namespace openai_object

#endif
