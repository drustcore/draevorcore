#include "AnthropicProvider.h"
#include "AiHttpClient.h"
#include "Log.h"
#include "json.hpp"

using json = nlohmann::json;

namespace
{
    const char* ANTHROPIC_HOST = "api.anthropic.com";
    const char* ANTHROPIC_PATH = "/v1/messages";
    const char* ANTHROPIC_VERSION = "2023-06-01";
}

AnthropicProvider::AnthropicProvider(std::string const& apiKey, std::string const& model,
    uint32 maxTokens, uint32 timeoutMs, uint32 maxRetries, std::string const& workspaceId)
    : m_apiKey(apiKey), m_model(model), m_maxTokens(maxTokens), m_timeoutMs(timeoutMs), m_maxRetries(maxRetries),
      m_workspaceId(workspaceId)
{
}

AiTurnResult AnthropicProvider::SendTurn(std::string const& systemPrompt,
    std::vector<AiConversationMessage> const& history,
    std::vector<AiToolDefinition> const& tools)
{
    AiTurnResult result;

    if (m_apiKey.empty())
    {
        result.error = "AI Quest Assistant is enabled but no API key is configured (AIQuestAssistant.ApiKey)";
        return result;
    }

    json request;
    request["model"] = m_model;
    request["max_tokens"] = m_maxTokens;
    if (!systemPrompt.empty())
        request["system"] = systemPrompt;

    json messages = json::array();
    for (AiConversationMessage const& msg : history)
    {
        json entry;
        entry["role"] = msg.role;
        // contentJson is a pre-rendered JSON value (string or array) - parse
        // it back in rather than nesting it as a raw string.
        try
        {
            entry["content"] = json::parse(msg.contentJson);
        }
        catch (json::parse_error const&)
        {
            entry["content"] = msg.contentJson; // fall back to a plain string content block
        }
        messages.push_back(entry);
    }
    request["messages"] = messages;

    if (!tools.empty())
    {
        json toolArray = json::array();
        for (AiToolDefinition const& tool : tools)
        {
            json toolJson;
            toolJson["name"] = tool.name;
            toolJson["description"] = tool.description;
            try
            {
                toolJson["input_schema"] = json::parse(tool.inputSchemaJson);
            }
            catch (json::parse_error const& e)
            {
                result.error = std::string("Internal error: malformed input_schema for tool '") + tool.name + "': " + e.what();
                return result;
            }
            toolArray.push_back(toolJson);
        }
        request["tools"] = toolArray;
    }

    std::string body = request.dump();
    std::string headers =
        "x-api-key: " + m_apiKey + "\r\n"
        "anthropic-version: " + std::string(ANTHROPIC_VERSION) + "\r\n"
        "content-type: application/json\r\n";

    // Required by Anthropic when the API key is not scoped to a single
    // workspace - confirmed live: without it the API returns
    // invalid_request_error "This API key is not scoped to a workspace...".
    if (!m_workspaceId.empty())
        headers += "anthropic-workspace-id: " + m_workspaceId + "\r\n";

    AiHttpClient::Response httpResponse;
    uint32 attempts = m_maxRetries + 1;
    for (uint32 attempt = 0; attempt < attempts; ++attempt)
    {
        httpResponse = AiHttpClient::PostJson(ANTHROPIC_HOST, ANTHROPIC_PATH, headers, body, m_timeoutMs);

        if (httpResponse.success && httpResponse.statusCode < 500)
            break; // got a definite answer (2xx or a 4xx client error) - retrying won't help a 4xx, but we still return it below

        TC_LOG_ERROR("misc", "AiQuestAssistant: Anthropic request attempt %u/%u failed (status %u): %s",
            attempt + 1, attempts, httpResponse.statusCode, httpResponse.error.c_str());
    }

    if (!httpResponse.success)
    {
        result.error = "Network error contacting Anthropic API: " + httpResponse.error;
        return result;
    }

    json parsed;
    try
    {
        parsed = json::parse(httpResponse.body);
    }
    catch (json::parse_error const& e)
    {
        result.error = std::string("Anthropic API returned a non-JSON or malformed response: ") + e.what();
        return result;
    }

    if (parsed.contains("type") && parsed["type"].is_string() && parsed["type"].get<std::string>() == "error")
    {
        std::string errType = parsed.value("error", json::object()).value("type", "unknown_error");
        std::string errMsg = parsed.value("error", json::object()).value("message", "(no message)");
        result.error = "Anthropic API error [" + errType + "]: " + errMsg;
        return result;
    }

    if (httpResponse.statusCode < 200 || httpResponse.statusCode >= 300)
    {
        result.error = "Anthropic API returned HTTP " + std::to_string(httpResponse.statusCode) + " with an unrecognized body shape";
        return result;
    }

    if (!parsed.contains("content") || !parsed["content"].is_array())
    {
        result.error = "Anthropic API response missing expected 'content' array";
        return result;
    }

    for (auto const& block : parsed["content"])
    {
        if (!block.contains("type") || !block["type"].is_string())
            continue;

        std::string blockType = block["type"].get<std::string>();
        if (blockType == "text" && block.contains("text"))
        {
            if (!result.assistantText.empty())
                result.assistantText += "\n";
            result.assistantText += block["text"].get<std::string>();
        }
        else if (blockType == "tool_use")
        {
            AiToolCall call;
            call.id = block.value("id", "");
            call.name = block.value("name", "");
            call.inputJson = block.contains("input") ? block["input"].dump() : "{}";
            result.toolCalls.push_back(call);
        }
    }

    result.rawAssistantContentJson = parsed["content"].dump();

    std::string stopReason = parsed.value("stop_reason", "");
    result.isFinal = (stopReason != "tool_use");
    result.success = true;

    return result;
}
