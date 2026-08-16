#include "mcp_client.h"
#include <httplib.h>
#include <stdexcept>

namespace mcp {

class HttpTransport::Impl {
public:
    Impl(const std::string& host, int port) : host_(host), port_(port), client_(host, port) {
        client_.set_connection_timeout(5, 0);
        client_.set_read_timeout(30, 0);
    }

    json Send(const json& request) {
        auto res = client_.Post("/jsonrpc", request.dump(), "application/json");

        if(!res) {
            throw std::runtime_error("Failed to connect to MCP server at " + host_ +
                                    ":" + std::to_string(port_));
        }

        if(res->status != 200) {
            throw std::runtime_error("HTTP error: " + std::to_string(res->status));
        }

        try {
            return json::parse(res->body);
        } catch (const json::exception& e){
            throw std::runtime_error("Failed to parse JSON response: " + std::string(e.what()));
        }
    }

private:
    std::string host_;
    int port_;
    httplib::Client client_;
};

HttpTransport::HttpTransport(const std::string& host, int port) : impl_(std::make_unique<Impl>(host, port)) {

}

HttpTransport::~HttpTransport() = default;

json HttpTransport::Send(const json& request) {
    return impl_->Send(request);
}

McpClient::McpClient(const std::string& host, int port) : transport_(std::make_unique<HttpTransport>(host, port)) {

}

McpClient::~McpClient() = default;

json McpClient::SendRequest(const std::string& method, const json& params) {
    last_error_.clear();

    try {
        json request = {
            {"jsonrpc", "2.0"},
            {"method", method},
            {"params", params},
            {"id", ++request_id_}
        };

        json response = transport_->Send(request);

        if(response.contains("error")) {
            last_error_ = response["error"]["message"].get<std::string>();
            throw std::runtime_error("MCP error : " + last_error_);
        }

        return response["result"];
    } catch (const std::exception& e) {
        last_error_ = e.what();
        throw;
    }
}

InitializeResult McpClient::Initialize() {
    json result = SendRequest("initialize", json::object());
    return InitializeResult::FromJson(result);
}

std::vector<Tool> McpClient::ListTools() {
    json result = SendRequest("tools/list", json::object());

    std::vector<Tool> tools;
    for(const auto& tool_json : result["tools"]) {
        tools.push_back(Tool::FromJson(tool_json));
    }
    return tools;
}

ToolResult McpClient::CallTool(const std::string& name, const json& arguments) {
    json params = {
        {"name", name},
        {"arguments", arguments}
    };

    json result = SendRequest("tools/call", params);
    return ToolResult::FromJson(result);
}

std::vector<Resource> McpClient::ListResources() {
    json result = SendRequest("resources/list", json::object());

    std::vector<Resource> resources;
    for(const auto& res_json : result["resources"]) {
        resources.push_back(Resource::FromJson(res_json));
    }
    return resources;
}

ResourceContent McpClient::ReadResource(const std::string& uri) {
    json params = {{"uri", uri}};
    json result = SendRequest("resources/read", params);

    return ResourceContent::FromJson(result["content"][0]);
}

std::vector<Prompt> McpClient::ListPrompts() {
    json result = SendRequest("prompts/list", json::object());

    std::vector<Prompt> prompts;
    for(const auto& prompt_json : result["prompts"]) {
        prompts.push_back(Prompt::FromJson(prompt_json));
    }

    return prompts;
}

std::vector<PromptMessage> McpClient::GetPrompt(const std::string& name, const json& arguments) {
    json params = {
        {"name", name},
        {"arguments", arguments}
    };

    json result = SendRequest("prompts/get", params);

    std::vector<PromptMessage> messages;
    for(const auto& msg_json : result["messages"]) {
        messages.push_back(PromptMessage::FromJson(msg_json));
    }
    return messages;
}

std::string McpClient::GetLastError() const {
    return last_error_;
}
}