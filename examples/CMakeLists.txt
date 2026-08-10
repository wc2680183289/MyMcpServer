add_executable(demo_http_jsonrpc
    demo_http_jsonrpc.cpp
    ../src/json_rpc/http_jsonrpc.cpp
    ../src/json_rpc/stdio_jsonrpc.cpp
    ../src/json_rpc/jsonrpc_serialization.cpp
    ../src/logger/logger.cpp
    ../src/config/config.cpp)

target_include_directories(demo_http_jsonrpc PRIVATE ${CMAKE_SOURCE_DIR}/src)

target_link_libraries(demo_http_jsonrpc PRIVATE
    nlohmann_json::nlohmann_json
    spdlog::spdlog
    httplib::httplib)