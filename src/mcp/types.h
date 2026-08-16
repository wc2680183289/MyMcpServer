#pragma once

#include <nlohmann/json.hpp>
#include <string>
#include <vector>
#include <optional>
#include <variant>

namespace mcp {

using json = nlohmann::json;

constexpr const char* LATEST_PROTOCOL_VERSION = "2024-11-05";
constexpr const char* DEFAULT_NEGOTIATED_VERSION = "2024-11-05";

using ProgressToken = std::variant<std::string, int64_t>;

using Cursor = std::string;

enum class Role {
    User,
    Assistant
};

struct ToolInputSchema {
    std::string type = "object";
    json properties;
    std::vector<std::string> required;

    json ToJson() const;
    static ToolInputSchema FromJson(const json& j);
};

struct Tool {
    std::string name;
    std::string description;
    ToolInputSchema input_schema;

    json ToJson() const;
    static Tool FromJson(const json& j);
};

struct ContentItem {
    std::string type;
    std::optional<std::string> text;
    std::optional<std::string> data;
    std::optional<std::string> mime_type;
    std::optional<std::string> uri;

    json ToJson() const;
    static ContentItem FromJson(const json& j);
};

struct ToolResult {
    std::vector<ContentItem> content;
    bool is_error = false;

    json ToJson() const;
    static ToolResult FromJson(const json& j);
};

struct Resource {
    std::string uri;
    std::string name;
    std::optional<std::string> description;
    std::optional<std::string> mime_type;

    json ToJson() const;
    static Resource FromJson(const json& j);
};

struct ResourceContent {
    std::string uri;
    std::optional<std::string> mime_type;
    std::string text;
    std::optional<std::string> blob;

    json ToJson() const;
    static ResourceContent FromJson(const json& j);
};

struct PromptArgument {
    std::string name;
    std::optional<std::string> description;
    bool required = false;

    json ToJson() const;
    static PromptArgument FromJson(const json& j);
};

struct Prompt {
    std::string name;
    std::optional<std::string> description;
    std::vector<PromptArgument> arguments;

    json ToJson() const;
    static Prompt FromJson(const json& j);
};

struct PromptMessage {
    Role role;
    json content;

    json ToJson() const;
    static PromptMessage FromJson(const json& j);
};

struct ServerCapabilities {

    struct ToolsCapability {
        bool list_changed = false;

        json ToJson() const;
        static ToolsCapability FromJson(const json& j);
    };

    struct ResourcesCapability {
        bool subscribe = false;
        bool list_changed = false;

        json ToJson() const;
        static ResourcesCapability FromJson(const json& j);
    };

    struct PromptsCapability {
        bool list_changed = false;

        json ToJson() const;
        static PromptsCapability FromJson(const json& j);
    };

    std::optional<ToolsCapability> tools;
    std::optional<ResourcesCapability> resources;
    std::optional<PromptsCapability> prompts;
    std::optional<json>logging;

    json ToJson() const;
    static ServerCapabilities FromJson(const json& j);
};

struct ServerInfo {
    std::string name;
    std::string version;

    json ToJson() const;
    static ServerInfo FromJson(const json& j);
};

struct InitializeResult {
    std::string protocol_version;
    ServerCapabilities capabilities;
    ServerInfo server_info;

    json ToJson() const;
    static InitializeResult FromJson(const json& j);
};

}