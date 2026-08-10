#pragma once

#include "jsonrpc.h"
#include <string>
#include <functional>
#include <memory>
#include <atomic>

namespace mcp {

class HttpJsonRpcServer {
public:

    explicit HttpJsonRpcServer(JsonRpcDispatcher dispatcher);

    HttpJsonRpcServer(JsonRpcDispatcher dispatcher, const std::string& host, int port);

    ~HttpJsonRpcServer();

    HttpJsonRpcServer(const HttpJsonRpcServer&) = delete;
    HttpJsonRpcServer& operator=(const HttpJsonRpcServer&) = delete;

    void Run();

    void Stop();

    bool IsRunning() const { return running_.load(); }

    const std::string& GetHost() const { return host_; }

    int GetPort() const { return port_; }

    using SseCallback = std::function<void(const std::function<void(const std::string&)>&)>;

    void RegisterSseEndpoint(const std::string& path, SseCallback callback);

private:
    JsonRpcDispatcher dispatcher_;
    std::string host_;
    int port_;
    std::atomic<bool> running_{false};

    class Impl;
    std::unique_ptr<Impl> impl_;

    std::string HandleRequest(const std::string& request_body);
    std::string HandleSingleRequest(const json& request_json);
    std::string HandleRequestArray(const json& request_json);
};
}