#include <nlohmann/json.hpp>
#include <iostream>
#include <string>
#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>

int main() {

    auto console = spdlog::stdout_color_mt("console");
    nlohmann::json j = {
        {"hello", "mcp"},
        {"age", 30},
        {"is_student", false}
    };
    std::cout << j.dump(2) << std::endl;

    std::string jsonString = R"({"city": "New York", "population": 800000})";
    
    nlohmann::json parsedJson = nlohmann::json::parse(jsonString);

    std::cout << "City: " <<parsedJson["city"] << std::endl;

    console->info("hello from spdlog");
    console->warn("json size = {}", j.size());
    return 0;
}