#include "AiHttpClient.h"
#include "Log.h"

#ifdef _WIN32

#include <winhttp.h>
#pragma comment(lib, "winhttp.lib")

namespace
{
    std::wstring Utf8ToWide(std::string const& s)
    {
        if (s.empty())
            return std::wstring();

        int needed = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
        std::wstring out(needed, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &out[0], needed);
        return out;
    }
}

AiHttpClient::Response AiHttpClient::PostJson(std::string const& host, std::string const& path,
    std::string const& extraHeaders, std::string const& jsonBody, uint32 timeoutMs)
{
    Response response;

    HINTERNET hSession = WinHttpOpen(L"DraenorCore-AiQuestAssistant/1.0",
        WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);

    if (!hSession)
    {
        response.error = "WinHttpOpen failed";
        return response;
    }

    WinHttpSetTimeouts(hSession, (int)timeoutMs, (int)timeoutMs, (int)timeoutMs, (int)timeoutMs);

    HINTERNET hConnect = WinHttpConnect(hSession, Utf8ToWide(host).c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!hConnect)
    {
        response.error = "WinHttpConnect failed";
        WinHttpCloseHandle(hSession);
        return response;
    }

    HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"POST", Utf8ToWide(path).c_str(),
        nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);

    if (!hRequest)
    {
        response.error = "WinHttpOpenRequest failed";
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return response;
    }

    bool ok = true;
    std::wstring wHeaders = Utf8ToWide(extraHeaders);

    if (!wHeaders.empty())
        ok = WinHttpAddRequestHeaders(hRequest, wHeaders.c_str(), (DWORD)wHeaders.size(), WINHTTP_ADDREQ_FLAG_ADD) != FALSE;

    if (ok)
    {
        ok = WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
            (LPVOID)jsonBody.data(), (DWORD)jsonBody.size(), (DWORD)jsonBody.size(), 0) != FALSE;
    }

    if (ok)
        ok = WinHttpReceiveResponse(hRequest, nullptr) != FALSE;

    if (ok)
    {
        DWORD statusCode = 0;
        DWORD statusSize = sizeof(statusCode);
        WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
            WINHTTP_HEADER_NAME_BY_INDEX, &statusCode, &statusSize, WINHTTP_NO_HEADER_INDEX);
        response.statusCode = (uint32)statusCode;

        for (;;)
        {
            DWORD available = 0;
            if (!WinHttpQueryDataAvailable(hRequest, &available) || available == 0)
                break;

            std::string chunk(available, '\0');
            DWORD read = 0;
            if (!WinHttpReadData(hRequest, &chunk[0], available, &read))
                break;

            chunk.resize(read);
            response.body += chunk;
        }

        response.success = true;
    }
    else
    {
        DWORD err = GetLastError();
        response.error = "WinHTTP request failed, error code " + std::to_string(err);
    }

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);

    return response;
}

#else // !_WIN32

AiHttpClient::Response AiHttpClient::PostJson(std::string const&, std::string const&,
    std::string const&, std::string const&, uint32)
{
    // Not implemented: this feature was verified and built only against the
    // Windows/MSVC toolchain used by this repository (see research doc
    // section 5). Porting to Linux means switching this one file to libcurl
    // (or another client) - nothing else in the AI Quest Assistant module
    // depends on WinHTTP directly.
    Response response;
    response.error = "AI Quest Assistant HTTP client is only implemented for Windows (WinHTTP) in this build";
    return response;
}

#endif
