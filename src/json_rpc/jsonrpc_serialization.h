#pragma once

#include "jsonrpc.h"

namespace mcp {

void to_json(json& j, const JsonRpcRequest& req);
void from_json(const json& j, JsonRpcRequest& req);
void to_json(json& j, const JsonRpcError& err);
void from_json(const json& j, JsonRpcError& err);
void to_json(json& j, const JsonRpcResponse& res);
void from_json(const json& j, JsonRpcResponse& res);
}