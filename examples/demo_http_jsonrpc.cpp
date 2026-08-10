#include "json_rpc/jsonrpc.h"
#include "json_rpc/http_jsonrpc.h"
#include "logger/logger.h"
#include <iostream>

int main() {
    mcp::logger::Logger::getInstance().init("demo", "", 0, 0, true);

    mcp::JsonRpcDispatcher d;
    d.registerHandler("echo", [](const mcp::json& params) {
        return params;
    });
    d.registerHandler("add", [](const mcp::json& params) {
        return mcp::json(params[0].get<int>() + params[1].get<int>());
    });

    mcp::HttpJsonRpcServer server(std::move(d), "0.0.0.0", 8089);
    std::cout << "listening on :8089\n";
    server.Run();  // 阻塞
    return 0;
}