#include "http_jsonrpc.h"
#include "jsonrpc_serialization.h"
#include "logger.h"
#include "config.h"

#include <httplib.h>
#include <nlohmann/json.hpp>

namespace mcp {

class HttpJsonRpcServer::Impl {
public :
    httplib::Server server;

    Impl() {
        server.set_error_handler([](const httplib::Request& ,httplib::Response& res){
            json error_response = {
                {"jsonrpc", "2.0"},
                {"error", {
                    {"code", -32603},
                    {"message", "Internal server error"}
                }},
                {"id", nullptr}
            };
            res.set_content(error_response.dump(), "application/json");
        });
    }
};

json SafeId(const json& req) {
    if (!req.contains("id")) return nullptr;
    const auto& id = req["id"];
    if (id.is_string() || id.is_number() || id.is_null()) return id;
    return nullptr;
}

// 返回空字符串表示通过；非空是错误 message
std::string ValidateRequestFields(const json& req) {
    if (!req.contains("jsonrpc") ||
        !req["jsonrpc"].is_string() ||
        req["jsonrpc"].get<std::string>() != "2.0") {
        return "Invalid Request: jsonrpc must be \"2.0\"";
    }
    if (!req.contains("method") || !req["method"].is_string()) {
        return "Invalid Request: method must be a string";
    }
    if (req.contains("params")) {
        const auto& p = req["params"];
        if (!p.is_object() && !p.is_array()) {
            return "Invalid Request: params must be object or array";
        }
    }
    if (req.contains("id")) {
        const auto& id = req["id"];
        if (!id.is_string() && !id.is_number() && !id.is_null()) {
            return "Invalid Request: id must be string, number, or null";
        }
    }
    return {};
}

HttpJsonRpcServer::HttpJsonRpcServer(JsonRpcDispatcher dispatcher)
    : HttpJsonRpcServer(std::move(dispatcher), "0.0.0.0", MCP_CONFIG.GetServerPort())
{
    MCP_LOG_INFO("HTTP JSON-RPC server initialized from config");
}

HttpJsonRpcServer::HttpJsonRpcServer(JsonRpcDispatcher dispatcher, const std::string& host, int port) 
    : dispatcher_(std::move(dispatcher)), host_(host), port_(port), impl_(std::make_unique<Impl>())
{
    MCP_LOG_INFO("HTTP JSON-RPC server create on {} : {}", host_, port_);

    impl_->server.Post("/jsonrpc", [this](const httplib::Request& req, httplib::Response& res) {
        //允许任意来源访问
        res.set_header("Access-Control-Allow-Origin", "*");
        //允许用POST调接口，以及OPTIONS预检
        res.set_header("Access-Control-Allow-Methods", "POST, OPTIONS");
        //允许请求带Content-Type
        res.set_header("Access-Control-Allow-Headers", "Content-Type");

        try {
            std::string response = HandleRequest(req.body);
            if(response.empty()) {
                res.status = 204;
            } else {
                res.set_content(response, "application/json");
                res.status = 200;
            }
        } catch (const std::exception& e) {
            MCP_LOG_ERROR("Error handling request : {}", e.what());
            json error_response = {
                {"jsonrpc", "2.0"},
                {"error", {
                    {"code", -32603},
                    {"message", e.what()}
                }},
                {"id", nullptr}
            };
            res.set_content(error_response.dump(), "application/json");
            res.status = 500;
        }
    });

    impl_->server.Options("/jsonrpc", [](const httplib::Request& req, httplib::Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Methods", "POST, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");
        res.status = 204;
    });

    impl_->server.Get("/health", [](const httplib::Request& req, httplib::Response& res) {
        json health = {
            {"status", "ok"},
            {"service", "mcp-http-jsonrpc"}
        };
        res.set_content(health.dump(), "application/json");
    });

    //展示接口目录
    impl_->server.Get("/", [this](const httplib::Request& req, httplib::Response& res) {
        json info = {
            {"service", "MCP HTTP JSON-RPC Server"},
            {"version", "1.0.0"},
            {"endpoints", {
                {{"path", "/jsonrpc"}, {"method", "POST"}, {"description", "JSON_RPC 2.0 endpoint"}},
                {{"path", "/health"}, {"method", "GET"}, {"description", "Health check"}},
                {{"path", "/sse/events"}, {"method", "GET"}, {"description", "Server status event stream (SSE)"}},
                {{"path", "/sse/tool_calls"}, {"method", "GET"}, {"description", "Tool call monitoring stream (SSE)"}},
                {{"path", "/"}, {"method", "GET"}, {"description", "Server information"}}
            }}
        };
        res.set_content(info.dump(2), "application/json");
    });
}

void HttpJsonRpcServer::RegisterSseEndpoint(const std::string& path, SseCallback callback) {
    impl_->server.Get(path, [callback](const httplib::Request& req, httplib::Response& res) {
        //告诉客户端这是SSE流
        res.set_header("Content-Type", "text/event-stream");
        //不要缓存，保持实时
        res.set_header("Cache-Control", "no-cache");
        //长连接，持续推送
        res.set_header("Connection", "keep-alive");
        //允许浏览器跨域订阅
        res.set_header("Access-Control-Allow-Origin", "*");
        //若前面有Nginx，禁止缓存，避免事件被攒着不发
        res.set_header("X-Accel-Buffering", "no");

        res.set_chunked_content_provider(
            "text/event-stream",
            [callback](size_t offset, httplib::DataSink& sink) {
                auto send_event = [&sink](const std::string& data) {
                    std::string event = "data: " + data + "\n\n";
                    sink.write(event.c_str(), event.size());
                };

                try {
                    callback(send_event);
                } catch (const std::exception& e) {
                    MCP_LOG_ERROR("SSE callback error: {}", e.what());
                }
                return true;
            }
        );
    });
}

HttpJsonRpcServer::~HttpJsonRpcServer() {
    Stop();
}

void HttpJsonRpcServer::Run() {
    if(running_.exchange(true)) {
        MCP_LOG_WARN("Server is already running");
        return;
    }

    MCP_LOG_INFO("Starting HTTP JSON-RPC server on {} : {}", host_, port_);

    if(!impl_->server.listen(host_, port_)) {
        running_ = false;
        throw std::runtime_error("Failed to start HTTP server on " + host_ + ":" + std::to_string(port_));
    }

    MCP_LOG_INFO("HTTP JSON-RPC server stopped");
    running_ = false;
}

void HttpJsonRpcServer::Stop() {
    if(!running_.exchange(false)) {
        return;
    }

    MCP_LOG_INFO("Stopping HTTP JSON-RPC server...");
    impl_->server.stop();
}

std::string HttpJsonRpcServer::HandleRequestArray(const json& request_json) {

    if(request_json.empty()) {
        json error_resp = {
            {"jsonrpc", "2.0"},
            {"error", {
                {"code", jsonrpc_errc::InvalidRequest},
                {"message", "Invalid Request: empty batch"}
            }},
            {"id", nullptr}
        };
        return error_resp.dump();
    }
    json batch_response = json::array();

    for(const auto& single_req_json : request_json) {
        auto err = ValidateRequestFields(single_req_json);
        if (!err.empty()) {
            json error_resp = {
                {"jsonrpc", "2.0"},
                {"error", {
                    {"code", jsonrpc_errc::InvalidRequest},
                    {"message", err}
                }},
                {"id", SafeId(single_req_json)}
            };
            batch_response.push_back(error_resp);
            continue;
        }
        try {
            JsonRpcRequest req;
            req.jsonrpc = "2.0";
            req.method = single_req_json.at("method").get<std::string>();

            if(single_req_json.contains("id")) {
                req.id = single_req_json["id"];
            }

            if(single_req_json.contains("params")) {
                req.params = single_req_json["params"];
            }

            if(!req.id.has_value()) {
                if(dispatcher_.hasHandler(req.method)) {
                    dispatcher_.call(req.method, req.params.value_or(json::object()));
                }
                continue;
            }
            JsonRpcResponse resp;
            resp.jsonrpc = "2.0";
            resp.id = *req.id;

            try {
                if(!dispatcher_.hasHandler(req.method)) {
                    resp.error = JsonRpcError{
                        jsonrpc_errc::MethodNotFound,
                        "Method not found: " + req.method,
                        std::nullopt
                    };
                } else {
                    resp.result = dispatcher_.call(req.method, req.params.value_or(json::object()));
                }
            } catch (const std::exception& e) {
                resp.error = JsonRpcError{
                    jsonrpc_errc::InternalError,
                    e.what(),
                    std::nullopt
                };
            }

            json resp_json = {{"jsonrpc", resp.jsonrpc}, {"id", resp.id}};
            if(resp.result.has_value()) {
                resp_json["result"] = *resp.result;
            }
            if(resp.error.has_value()) {
                resp_json["error"] = {
                    {"code", resp.error->code},
                    {"message", resp.error->message}
                };
                if(resp.error->data.has_value()) {
                    resp_json["error"]["data"] = *resp.error->data;
                }
            }
            batch_response.push_back(resp_json);
        } catch (const std::exception& e) {
            MCP_LOG_ERROR("Error in batch request : {}", e.what());
            json error_resp = {
                {"jsonrpc", "2.0"},
                {"error", {
                    {"code", jsonrpc_errc::InternalError},
                    {"message", e.what()}
                }},
                {"id", nullptr}
            };
            batch_response.push_back(error_resp);
        }
    }
    if(batch_response.empty()) {
        MCP_LOG_DEBUG("Batch only have notifications, no response");
        return "";
    }
    std::string response = batch_response.dump();
    MCP_LOG_DEBUG("Batch response: {}", response);
    return response;
}

std::string HttpJsonRpcServer::HandleSingleRequest(const json& request_json) {

    auto err = ValidateRequestFields(request_json);
    if (!err.empty()) {
        json error_resp = {
            {"jsonrpc", "2.0"},
            {"error", {
                {"code", jsonrpc_errc::InvalidRequest},
                {"message", err}
            }},
            {"id", SafeId(request_json)}
        };
        return error_resp.dump();
    }

    JsonRpcRequest request;
    request.jsonrpc = "2.0";
    request.method = request_json.at("method").get<std::string>();

    if(request_json.contains("id")) {
        request.id = request_json["id"];
    }

    if(request_json.contains("params")) {
        request.params = request_json["params"];
    }

    if(!request.id.has_value()) {
        if(dispatcher_.hasHandler(request.method)) {
            dispatcher_.call(request.method, request.params.value_or(json::object()));
        }
        MCP_LOG_DEBUG("Notification request, no response");
        return "";
    }

    JsonRpcResponse response;
    response.jsonrpc = "2.0";
    response.id = *request.id;

    try {
        if(!dispatcher_.hasHandler(request.method)) {
            response.error = JsonRpcError{
                jsonrpc_errc::MethodNotFound,
                "Method not found: " + request.method,
                std::nullopt
            };
        } else {
            response.result = dispatcher_.call(request.method, request.params.value_or(json::object()));
        }
    } catch (const std::exception& e) {
        response.error = JsonRpcError{
            jsonrpc_errc::InternalError,
            e.what(),
            std::nullopt
        };
    }

    json response_json = {{"jsonrpc", response.jsonrpc}, {"id", response.id}};
    if(response.result.has_value()) {
        response_json["result"] = *response.result;
    }
    if(response.error.has_value()) {
        response_json["error"] = {
            {"code", response.error->code},
            {"message", response.error->message}
        };
        if(response.error->data.has_value()) {
            response_json["error"]["data"] = *response.error->data;
        }
    }

    std::string response_str = response_json.dump();

    return response_str;
}

std::string HttpJsonRpcServer::HandleRequest(const std::string& request_body) {
    MCP_LOG_DEBUG("Request body : {}", request_body);

    try {
        json request_json = json::parse(request_body);

        if(request_json.is_array()) {
            return HandleRequestArray(request_json);
        }
        return HandleSingleRequest(request_json);
    } catch (const json::parse_error& e) {
        MCP_LOG_ERROR("JSON parse error : {}", e.what());
        json error_response = {
            {"jsonrpc", "2.0"},
            {"error", {
                {"code", jsonrpc_errc::ParseError},
                {"message", std::string("Parse error: ") + e.what()}
            }},
            {"id", nullptr}
        };
        return error_response.dump();
    } catch (const std::exception& e) {
        MCP_LOG_ERROR("Error handling request: {}", e.what());
        json error_response = {
            {"jsonrpc", "2.0"},
            {"error", {
                {"code", jsonrpc_errc::InternalError},
                {"message", std::string{"Internal error: "} + e.what()}
            }},
            {"id", nullptr}
        };
        return error_response.dump();
    }
}
}