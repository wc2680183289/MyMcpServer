find_package(Threads REQUIRED)

add_library(mcp_lib STATIC
    config/config.cpp
    logger/logger.cpp
    json_rpc/stdio_jsonrpc.cpp
    json_rpc/jsonrpc_serialization.cpp
    json_rpc/http_jsonrpc.cpp
    mcp/types.cpp
    mcp/mcp_server.cpp
)

target_include_directories(mcp_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/config
    ${CMAKE_CURRENT_SOURCE_DIR}/logger
    ${CMAKE_CURRENT_SOURCE_DIR}/json_rpc
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp
)

target_link_libraries(mcp_lib PUBLIC
    Threads::Threads
    nlohmann_json::nlohmann_json
    spdlog::spdlog
    httplib::httplib
)

add_executable(mcp_server
    mcp_server_main.cpp
)

target_link_libraries(mcp_server PRIVATE mcp_lib)

add_library(mcp_client_sdk STATIC
    mcp_client/mcp_client.cpp
)

target_include_directories(mcp_client_sdk PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_client
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp
)

target_link_libraries(mcp_client_sdk PUBLIC
    mcp_lib
    httplib::httplib
)

# 早期 demo（可选保留）
add_executable(main main.cpp)
add_executable(server server.cpp)
add_executable(client client.cpp)

target_link_libraries(client PRIVATE httplib::httplib)
target_link_libraries(server PRIVATE httplib::httplib)
target_link_libraries(main PRIVATE
    nlohmann_json::nlohmann_json
    spdlog::spdlog
    httplib::httplib
)
