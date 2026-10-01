////////////////////////////////////////////////////////////////////////////////
//
// AI Quest Assistant - AI provider abstraction
//
// Nothing in the tool-calling engine (AiQuestAssistantMgr) talks to Claude
// directly - it only talks to this interface. Swapping providers means
// writing one new class, not touching the analysis/proposal/validation
// pipeline. See docs/AI_QUEST_ASSISTANT_ARCHITECTURE.md.
//
////////////////////////////////////////////////////////////////////////////////

#ifndef AI_QUEST_ASSISTANT_IAIPROVIDER_H
#define AI_QUEST_ASSISTANT_IAIPROVIDER_H

#include <string>
#include <vector>

// A tool the provider is allowed to call. inputSchemaJson is a raw JSON
// Schema object (as text), e.g. {"type":"object","properties":{...},"required":[...]}.
struct AiToolDefinition
{
    std::string name;
    std::string description;
    std::string inputSchemaJson;
};

struct AiToolCall
{
    std::string id;        // provider-assigned id, must be echoed back in the tool_result
    std::string name;
    std::string inputJson; // raw JSON object (text) matching the tool's input_schema
};

// One entry of conversation history. contentJson is a *pre-rendered* JSON
// value (either a JSON string or a JSON array of content blocks) exactly as
// the provider's wire format expects for the "content" field - see
// AnthropicProvider for how it is produced/consumed. This history is only
// ever replayed back into the same provider within a single tool-calling
// loop, so a provider-specific shape here is deliberate, not a leak of
// abstraction: see docs/AI_QUEST_ASSISTANT_ARCHITECTURE.md.
struct AiConversationMessage
{
    std::string role; // "user" or "assistant"
    std::string contentJson;
};

struct AiTurnResult
{
    bool success = false;
    std::string error;             // set only when success == false; never contains the API key
    std::string assistantText;     // concatenated text content blocks, if any
    std::vector<AiToolCall> toolCalls; // tool_use blocks requested this turn, if any
    std::string rawAssistantContentJson; // the exact "content" array from the response, re-serialized; feed back into history as the assistant turn
    bool isFinal = false;          // true when the provider produced a final answer (stop_reason != tool_use)
};

class IAiProvider
{
public:
    virtual ~IAiProvider() {}

    // Blocking call. MUST only be invoked from the AI Quest Assistant worker
    // thread (see AiQuestAssistantRunnable), never the main world thread.
    virtual AiTurnResult SendTurn(std::string const& systemPrompt,
        std::vector<AiConversationMessage> const& history,
        std::vector<AiToolDefinition> const& tools) = 0;

    virtual char const* GetProviderName() const = 0;
};

#endif
