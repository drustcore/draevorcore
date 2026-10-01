////////////////////////////////////////////////////////////////////////////////
//
// AI Quest Assistant - minimal blocking HTTPS client
//
// Implemented with WinHTTP (a stable, unchanged-since-Vista Windows SDK API)
// instead of vendoring libcurl. See docs/AI_QUEST_ASSISTANT_RESEARCH.md
// section 5 for why: this repo has no HTTP client of any kind today, builds
// only with Visual Studio on Windows in this environment, and WinHTTP needs
// no new vendored dependency or CMake changes beyond linking one system lib
// (winhttp.lib, worldserver only).
//
// This class performs a SYNCHRONOUS, blocking network call. It must only be
// called from the dedicated AiQuestAssistantRunnable worker thread - never
// from the main world update thread. See
// docs/AI_QUEST_ASSISTANT_ARCHITECTURE.md "Threading model".
//
////////////////////////////////////////////////////////////////////////////////

#ifndef AI_QUEST_ASSISTANT_HTTP_CLIENT_H
#define AI_QUEST_ASSISTANT_HTTP_CLIENT_H

#include "Define.h"
#include <string>

class AiHttpClient
{
public:
    struct Response
    {
        bool success = false;
        uint32 statusCode = 0;
        std::string body;
        std::string error; // human-readable, set only when success == false; never contains the API key
    };

    // One blocking HTTPS POST with a JSON body. `host` must be a bare
    // hostname (no scheme), e.g. "api.anthropic.com". `extraHeaders` is a
    // single CRLF-joined header block (e.g. "x-api-key: xxx\r\nanthropic-version: 2023-06-01\r\n").
    // timeoutMs bounds every phase of the request (resolve/connect/send/receive).
    static Response PostJson(std::string const& host, std::string const& path,
        std::string const& extraHeaders, std::string const& jsonBody, uint32 timeoutMs);
};

#endif
