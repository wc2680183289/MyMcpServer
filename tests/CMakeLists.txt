add_executable(test_json test_json.cpp)
add_executable(test_config test_config.cpp ../src/config/config.cpp)
add_executable(test_logger test_logger.cpp ../src/logger/logger.cpp)

target_include_directories(test_config PRIVATE ../src/config)
target_include_directories(test_logger PRIVATE ../src/logger)

target_link_libraries(test_json PRIVATE
    nlohmann_json::nlohmann_json
    GTest::gtest_main
)
target_link_libraries(test_config PRIVATE 
    nlohmann_json::nlohmann_json
    GTest::gtest_main
)
target_link_libraries(test_logger PRIVATE 
    spdlog::spdlog
    GTest::gtest_main
)


include(GoogleTest)
gtest_discover_tests(test_json)
gtest_discover_tests(test_config)
gtest_discover_tests(test_logger)