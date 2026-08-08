#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

TEST(JsonBasic, ParseAndAccess) {
    nlohmann::json j = nlohmann::json::parse(R"({"hello":"mcp","age":30})");
    EXPECT_EQ(j["hello"], "mcp");
    EXPECT_EQ(j["age"], 30);
}

TEST(JsonBasic, DumpNotEmpty) {
    nlohmann::json j = {{"ok", true}};
    EXPECT_FALSE(j.dump().empty());
}