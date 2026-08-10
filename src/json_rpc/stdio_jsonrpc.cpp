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
    size_t content_length = 0;
    bool found_content_length = false;

    while(std::getline(in_, line)) {
        if(!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        if(line.empty()) {
            break;
        }

        auto colon = line.find(':');
        if(colon == std::string::npos) {
            continue;
        }

        std::string key = line.substr(0, colon);
        std::string val = line.substr(colon + 1);

        size_t pos = val.find_first_not_of(' ');
        if(pos != std::string::npos) {
            MCP_LOG_DEBUG("val : {}", val);
            val = val.substr(pos);
        }

        std::transform(key.begin(), key.end(), key.begin(), [](unsigned char c){ return std::tolower(c); });

        if(key == "content-length") {
            try {
                content_length = static_cast<size_t>(std::stoul(val));
                found_content_length = true;
            } catch(...) {
                MCP_LOG_ERROR("Invalid content_length: {}", val);
                return false;
            }
        }
    }
    MCP_LOG_INFO("Fount content-length: {}", found_content_length);
    MCP_LOG_INFO("Content-length: {}", content_length);

    if(!found_content_length) {
        return false;
    }

    if(content_length == 0) {
        return true;
    }

    out_body.resize(content_length);
    size_t already_read = 0;

    while(already_read < content_length) {
        const std::streamsize to_read = static_cast<std::streamsize>(content_length - already_read);
        in_.read(&out_body[already_read], to_read);

        const std::streamsize just_read = in_.gcount();
        if(just_read <= 0) {
            break;
        }

        already_read += static_cast<size_t>(just_read);

        if(!in_.good() && !in_.eof()) {
            break;
        }
    }

    if(already_read != content_length) {
        MCP_LOG_ERROR("Incomplete message: expected {} bytes, got {}", content_length, already_read);
        return false;
    }

    return true;

}

void StdioJsonRpcServer::writeMessage(const json& msg) {
    std::string payload = msg.dump();
    out_ << "Content-Length: " << payload.size() << "\r\n\r\n";
    out_ << payload;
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