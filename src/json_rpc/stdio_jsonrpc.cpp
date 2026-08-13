#include "jsonrpc.h"
#include "logger/logger.h"
#include "jsonrpc_serialization.h"

#include <iostream>
#include <sstream>
#include <limits>
#include <algorithm>
#include <cctype>
#include <stdexcept>

namespace mcp{

void JsonRpcDispatcher::registerHandler(const std::string& method, Handler handler) {
    handlers_[method] = std::move(handler);
}

bool JsonRpcDispatcher::hasHandler(const std::string& method) const {
    return handlers_.find(method) != handlers_.end();
}

json JsonRpcDispatcher::call(const std::string& method, const json& params) const {
    auto it = handlers_.find(method);
    if(it == handlers_.end()) {
        throw std::runtime_error("Method not found");
    }

    //将json参数传入处理函数
    return it->second(params);
}

StdioJsonRpcServer::StdioJsonRpcServer(JsonRpcDispatcher dispatcher) : dispatcher_(std::move(dispatcher)) {}

StdioJsonRpcServer::StdioJsonRpcServer(JsonRpcDispatcher dispatcher, std::istream& in, std::ostream& out)
    : dispatcher_(std::move(dispatcher)), in_(in), out_(out) {}

bool StdioJsonRpcServer::readMessage(std::string& out_body) {
    out_body.clear();

    std::string line;
    
    if(!std::getline(in_, line)) {
        return false;
    }

    if(!line.empty() && line.back() == '\r') {
        line.pop_back();
    }

    if(line.empty()) {
        return false;
    }

    out_body = std::move(line);
    return true;

}

void StdioJsonRpcServer::writeMessage(const json& msg) {
    std::string payload = msg.dump();
    out_ << payload << "\n";
    out_.flush();
}

JsonRpcResponse StdioJsonRpcServer::handleRequest(const JsonRpcRequest& req) {
    JsonRpcResponse resp;
    resp.jsonrpc = "2.0";
    if(req.id.has_value()) {
        resp.id = *req.id;
    } else {
        resp.id = nullptr;
    }

    try {
        if(req.jsonrpc != "2.0") {
            throw std::invalid_argument("Invalid Request: jsonrpc must be 2.0");
        }
        if(req.method.empty()) {
            throw std::invalid_argument("Invalid Request: method missing");
        }

        const std::string method = req.method;
        json params = req.params.has_value() ? *req.params : json::object();

        MCP_LOG_DEBUG("Handling method: {}", method);

        if(!dispatcher_.hasHandler(method)) {
            resp.error = JsonRpcError{jsonrpc_errc::MethodNotFound, "Method not found", std::nullopt};
            return resp;
        }

        try {
            //***调用对应的方法
            json result = dispatcher_.call(method, params);
            resp.result = std::move(result);
            resp.error.reset();
        } catch (const std::invalid_argument& ex) {
            resp.result.reset();
            resp.error = JsonRpcError{jsonrpc_errc::InvalidParams, ex.what(), std::nullopt};
        } catch (const std::exception& ex) {
            resp.result.reset();
            resp.error = JsonRpcError{jsonrpc_errc::InternalError, ex.what(), std::nullopt};
        }
    } catch (const std::invalid_argument& ex) {
        resp.result.reset();
        resp.error = JsonRpcError{jsonrpc_errc::InvalidRequest, ex.what(), std::nullopt};
    } catch (const json::parse_error& ex) {
        resp.result.reset();
        resp.error = JsonRpcError{jsonrpc_errc::ParseError, ex.what(), std::nullopt};
    } catch (const std::exception& ex) {
        resp.result.reset();
        resp.error = JsonRpcError{jsonrpc_errc::InternalError, ex.what(), std::nullopt};
    } 
    return resp;
}

void StdioJsonRpcServer::run() {
    MCP_LOG_INFO("JSON_RPC stdio server starting...");

    std::string body;

    while(true) {
        if(!readMessage(body)) {
            if(in_.eof()) {
                MCP_LOG_INFO("stdin EOF reached, exiting");
                break;
            }
            continue;
        }

        try {
            json j = json::parse(body);
            JsonRpcRequest req;
            try {
                req = j.get<JsonRpcRequest>();
            } catch (const std::exception& ex) {
                JsonRpcResponse resp;
                resp.id = j.contains("id") ? j["id"] : nullptr;
                resp.error = JsonRpcError{jsonrpc_errc::InvalidRequest, ex.what(), std::nullopt};
                writeMessage(json(resp));
                continue;
            }

            const bool is_notification = !req.id.has_value();
            auto resp = handleRequest(req);

            if(!is_notification) {
                writeMessage(json(resp));
            }
        } catch (const json::parse_error& ex) {
            MCP_LOG_ERROR("JSON parse error: {}", ex.what());
            JsonRpcResponse resp;
            resp.id = nullptr;
            resp.error = JsonRpcError{jsonrpc_errc::ParseError, ex.what(), std::nullopt};
            writeMessage(json(resp));
        }
    }
}
}