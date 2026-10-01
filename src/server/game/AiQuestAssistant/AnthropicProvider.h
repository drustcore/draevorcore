////////////////////////////////////////////////////////////////////////////////
//
// AI Quest Assistant - Anthropic Messages API provider
//
// Endpoint, headers, and JSON shape verified live in this session against
// https://api.anthropic.com/v1/messages (both a documentation fetch and,
// where the docs were ambiguous about the auth header, three real probe
// requests read the API's own error messages - see
// docs/AI_QUEST_ASSISTANT_RESEARCH.md section 6 for the exact evidence).
// Not verified: rate-limit headers, retry-after semantics, streaming -
// no real API key was used to check those. This client therefore never
// parses rate-limit headers it hasn't confirmed the shape of; it treats any
// non-2xx response as a plain failure with a bounded local retry count.
//
////////////////////////////////////////////////////////////////////////////////

#ifndef AI_QUEST_ASSISTANT_ANTHROPIC_PROVIDER_H
#define AI_QUEST_ASSISTANT_ANTHROPIC_PROVIDER_H

#include "IAiProvider.h"
#include "Define.h"

class AnthropicProvider : public IAiProvider
{
public:
    // workspaceId is optional (empty = omit the header). Required by
    // Anthropic when the API key is not scoped to a single workspace -
    // confirmed live against a real account: without it, the API returns
    // invalid_request_error "This API key is not scoped to a workspace...".
    AnthropicProvider(std::string const& apiKey, std::string const& model,
        uint32 maxTokens, uint32 timeoutMs, uint32 maxRetries, std::string const& workspaceId = "");

    AiTurnResult SendTurn(std::string const& systemPrompt,
        std::vector<AiConversationMessage> const& history,
        std::vector<AiToolDefinition> const& tools) override;

    char const* GetProviderName() const override { return "anthropic"; }

private:
    std::string m_apiKey;
    std::string m_model;
    uint32 m_maxTokens;
    uint32 m_timeoutMs;
    uint32 m_maxRetries;
    std::string m_workspaceId;
};

#endif
