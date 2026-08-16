#pragma once

#include "types.h"
#include <string>
#include <memory>
#include <vector>

namespace mcp {

class Transport {
public:
    virtual ~Transport() = default;
    virtual json Send(const json& request) = 0;
};

class HttpTransport : public Transport {
public:
    HttpTransport(const std::string& host, int port);
    ~HttpTransport();

    json Send(const json& request) override;

private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

class McpClient {
public:
    McpClient(const std::string& host, int port);

    ~McpClient();
    InitializeResult Initialize();

    std::vector<Tool> ListTools();

    ToolResult CallTool(const std::string& name, const json& arguments);

    std::vector<Resource> ListResources();

    ResourceContent ReadResource(const std::string& uri);

    std::vector<Prompt> ListPrompts();

    std::vector<PromptMessage> GetPrompt(const std::string& name, const json& arguments);

    std::string GetLastError() const;

    McpClient(const McpClient&) = delete;
    McpClient& operator=(const McpClient&) = delete;

private:
    json SendRequest(const std::string& method, const json& params);

    std::unique_ptr<Transport> transport_;
    int request_id_ = 0;
    std::string last_error_;
};

}