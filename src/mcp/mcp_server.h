#pragma once

#include "types.h"
#include <functional>
#include <unordered_map>
#include <memory>
#include <mutex>

namespace mcp {

class McpServer {
public:
    using ToolHandler = std::function<ToolResult(const json& arguments)>;

    using ResourceProvider = std::function<ResourceContent(const std::string& uri)>;

    using PromptGenerator = std::function<std::vector<PromptMessage>(const json& arguments)>;

    McpServer(const std::string& name, const std::string& version);

    InitializeResult GetInitializeResult() const;

    void SetCapabilities(const ServerCapabilities& capabilities);

    void RegisterTool(const Tool& tool, ToolHandler handler);

    std::vector<Tool> ListTools() const;

    ToolResult CallTool(const std::string& name, const json& arguments);

    bool HasTool(const std::string& name) const;

    void RegisterResource(const Resource& resource, ResourceProvider provider);

    std::vector<Resource> ListResources() const;

    ResourceContent ReadResource(const std::string& uri);

    bool HasResource(const std::string& uri) const;

    void RegisterPrompt(const Prompt& prompt, PromptGenerator generator);

    std::vector<Prompt> ListPrompts() const;

    std::vector<PromptMessage> GetPrompt(const std::string& name, const json& arguments);

    bool HasPrompt(const std::string& name) const;

    using SseEventCallback = std::function<void(const json&)>;
    void SetSseCallback(SseEventCallback callback);

private:
    ServerInfo server_info_;

    ServerCapabilities capabilities_;

    std::unordered_map<std::string, Tool> tools_;
    std::unordered_map<std::string, ToolHandler> tool_handlers_;
    mutable std::mutex tools_mutex_;

    std::unordered_map<std::string, Resource> resources_;
    std::unordered_map<std::string, ResourceProvider> resource_providers_;
    mutable std::mutex resources_mutex_;

    std::unordered_map<std::string, Prompt> prompts_;
    std::unordered_map<std::string, PromptGenerator> prompt_generators_;
    mutable std::mutex prompts_mutex_;

    SseEventCallback sse_callback_;
    mutable std::mutex sse_mutex_;
};

}