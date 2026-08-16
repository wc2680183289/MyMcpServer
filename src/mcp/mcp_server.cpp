#include "mcp_server.h"
#include "logger.h"
#include <stdexcept>
#include <ctime>

namespace mcp {

McpServer::McpServer(const std::string& name, const std::string& version) {
    server_info_.name = name;
    server_info_.version = version;

    capabilities_.tools = ServerCapabilities::ToolsCapability{false};
    capabilities_.resources = ServerCapabilities::ResourcesCapability{false, false};
    capabilities_.prompts = ServerCapabilities::PromptsCapability{false};
}

InitializeResult McpServer::GetInitializeResult() const {
    InitializeResult result;
    result.protocol_version = LATEST_PROTOCOL_VERSION;
    result.capabilities = capabilities_;
    result.server_info = server_info_;
    return result;
}

void McpServer::SetCapabilities(const ServerCapabilities& capabilities) {
    capabilities_ = capabilities;
}

void McpServer::RegisterTool(const Tool& tool, ToolHandler handler) {
    std::lock_guard<std::mutex> lock(tools_mutex_);

    if(tools_.find(tool.name) != tools_.end()) {
        throw std::runtime_error("Tool already registered " + tool.name);
    }

    tools_[tool.name] = tool;
    tool_handlers_[tool.name] = std::move(handler);

    MCP_LOG_INFO("Tool registered: {} ({})", tool.name, tool.description);

    {
        std::lock_guard<std::mutex> sse_lock(sse_mutex_);
        if(sse_callback_) {
            json event = {
                {"type", "tools_changed"},
                {"timestamp", std::time(nullptr)}
            };
            sse_callback_(event);
        }
    }
}

std::vector<Tool> McpServer::ListTools() const {
    std::lock_guard<std::mutex>lock(tools_mutex_);
    std::vector<Tool> result;
    result.reserve(tools_.size());

    for(const auto& [name, tool] : tools_) {
        result.push_back(tool);
    }

    return result;
}

ToolResult McpServer::CallTool(const std::string& name, const json& arguments) {
    std::lock_guard<std::mutex> lock(tools_mutex_);

    auto it = tool_handlers_.find(name);
    if(it == tool_handlers_.end()) {
        throw std::runtime_error("Tool not found " + name);
    }
    MCP_LOG_INFO("Use Tool: {}", name);

    {
        std::lock_guard<std::mutex> sse_lock(sse_mutex_);
        if(sse_callback_) {
            sse_callback_(json({
                {"type", "tool_call_start"},
                {"tool", name},
                {"arguments", arguments},
                {"timestamp", std::time(nullptr)}
            }));
        }
    }

    try {
        auto result = it->second(arguments);

        {
            std::lock_guard<std::mutex> sse_lock(sse_mutex_);
            if(sse_callback_) {
                sse_callback_(json({
                    {"type", "tool_call_end"},
                    {"tool", name},
                    {"success", !result.is_error},
                    {"timestamp", std::time(nullptr)}
                }));
            }
        }

        return result;
    } catch (const std::exception& e) {
        {
            std::lock_guard<std::mutex> sse_lock(sse_mutex_);
            if(sse_callback_) {
                sse_callback_(json({
                    {"type", "tool_call_error"},
                    {"tool", name},
                    {"error", e.what()},
                    {"timestamp", std::time(nullptr)}
                }));
            }
        }

        ToolResult error_result;
        error_result.is_error = true;
        ContentItem item;
        item.type = "text";
        item.text = std::string("Error calling tool: ") + e.what();
        error_result.content.push_back(item);
        return error_result;
    }
}

bool McpServer::HasTool(const std::string& name) const {
    std::lock_guard<std::mutex> lock(tools_mutex_);
    return tools_.find(name) != tools_.end();
}

void McpServer::RegisterResource(const Resource& resource, ResourceProvider provider) {
    std::lock_guard<std::mutex> lock(resources_mutex_);

    if(resources_.find(resource.uri) != resources_.end()) {
        throw std::runtime_error("Resource already registered: " + resource.uri);
    }

    resources_[resource.uri] = resource;
    resource_providers_[resource.uri] = std::move(provider);

    MCP_LOG_INFO("Resource registered : {}", resource.uri);
}

std::vector<Resource> McpServer::ListResources() const {
    std::lock_guard<std::mutex> lock(resources_mutex_);

    std::vector<Resource> result;
    result.reserve(resources_.size());
    for (const auto& [uri, resource] : resources_) {
        result.push_back(resource);
    }
    return result;
}

ResourceContent McpServer::ReadResource(const std::string& uri) {
    std::lock_guard<std::mutex> lock(resources_mutex_);

    auto it = resource_providers_.find(uri);
    if (it == resource_providers_.end()) {
        throw std::runtime_error("Resource not found: " + uri);
    }
    MCP_LOG_INFO("Use Resource: {}", uri);
    return it->second(uri);
}

bool McpServer::HasResource(const std::string& uri) const {
    std::lock_guard<std::mutex> lock(resources_mutex_);
    return resources_.find(uri) != resources_.end();
}

void McpServer::RegisterPrompt(const Prompt& prompt, PromptGenerator generator) {
    std::lock_guard<std::mutex>lock(prompts_mutex_);

    if(prompts_.find(prompt.name) != prompts_.end()) {
        throw std::runtime_error("Prompt already registered: " + prompt.name);
    }

    prompts_[prompt.name] = prompt;
    prompt_generators_[prompt.name] = std::move(generator);
}

std::vector<Prompt> McpServer::ListPrompts() const {
    std::lock_guard<std::mutex> lock(prompts_mutex_);

    std::vector<Prompt> result;
    result.reserve(prompts_.size());

    for(const auto& [name, prompt] : prompts_) {
        result.push_back(prompt);
    }

    return result;
}

std::vector<PromptMessage>McpServer::GetPrompt(const std::string& name, const json& arguments) {
    std::lock_guard<std::mutex> lock(prompts_mutex_);

    auto it = prompt_generators_.find(name);
    if(it == prompt_generators_.end()) {
        throw std::runtime_error("Prompt not found: " + name);
    }
    MCP_LOG_INFO("Use Prompt: {}", name);

    try {
        return it->second(arguments);
    } catch (const std::exception& e) {
        MCP_LOG_ERROR("Failed to generator prompt '{}': {}", name, e.what());
        throw;
    }
}

bool McpServer::HasPrompt(const std::string& name) const {
    std::lock_guard<std::mutex> lock(prompts_mutex_);
    return prompts_.find(name) != prompts_.end();
}

void McpServer::SetSseCallback(SseEventCallback callback) {
    std::lock_guard<std::mutex> lock(sse_mutex_);
    sse_callback_ = std::move(callback);
}
}