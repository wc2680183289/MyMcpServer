#include "jsonrpc_serialization.h"

namespace mcp {

void to_json(json& j, const JsonRpcRequest& req) {
    j = json{{"jsonrpc", "2.0"}, {"method", req.method}};
    if(req.id.has_value()) {
        j["id"] = *req.id;
    }
    if(req.params.has_value()) {
        j["params"] = *req.params;
    }
}

void from_json(const json& j, JsonRpcRequest& req) {
    req.jsonrpc = j.at("jsonrpc").get<std::string>();
    req.method = j.at("method").get<std::string>();
    if(j.contains("id")) {
        req.id = j.at("id");
    } else {
        req.id.reset();
    }
    if(j.contains("params")) {
        req.params = j.at("params");
    } else {
        req.params.reset();
    }
}

void to_json(json& j, const JsonRpcError& err) {
    j = json{{"code", err.code}, {"message", err.message}};
    if(err.data) {
        j["data"] = *err.data;
    }
}

void from_json(const json& j, JsonRpcError& err) {
    err.code = j.at("code").get<int>();
    err.message = j.at("message").get<std::string>();
    if(j.contains("data")) {
        err.data = j.at("data");
    } else {
        err.data.reset();
    }
}

void to_json(json& j, const JsonRpcResponse& res) {
    j = json{{"jsonrpc", "2.0"}, {"id", res.id}};

    if(res.error.has_value()) {
        j["error"] = *res.error;
    } else if(res.result.has_value()) {
        j["result"] = *res.result;
    }
}

void from_json(const json& j, JsonRpcResponse& res) {
    res.jsonrpc = j.at("jsonrpc").get<std::string>();
    res.id = j.at("id");

    if(j.contains("error")) {
        res.error = j.at("error").get<JsonRpcError>();
        res.result.reset();
    } else if (j.contains("result")) {
        res.result = j.at("result");
        res.error.reset();
    } else {
        res.result.reset();
        res.error.reset();
    }
}
}