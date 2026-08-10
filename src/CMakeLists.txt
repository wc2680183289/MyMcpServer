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
