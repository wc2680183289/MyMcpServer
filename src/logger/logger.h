#pragma once

#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/fmt/ostr.h>
#include <memory>
#include <string>

namespace mcp{
namespace logger{

class Logger {
public:
    static Logger& getInstance();

    void init(const std::string& logger_name = "mcp",
              const std::string& log_file_path = "",
              size_t max_file_size = 10 * 1024 * 1024,
              size_t max_files = 5,
              bool console_output = true);
    
    void setLevel(spdlog::level::level_enum level);

    std::shared_ptr<spdlog::logger> getLogger();

    void flush();

    void shutdown();

private:
    Logger() = default;
    ~Logger();
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    std::shared_ptr<spdlog::logger> m_logger;
    bool m_initialized = false;
};

}
}

#define MCP_LOG_INIT(name, ...) mcp::logger::Logger::getInstance().init(name, ##__VA_ARGS__)

#define MCP_LOG_SET_LEVEL(level) mcp::logger::Logger::getInstance().setLevel(level)

#define MCP_LOG_FLUSH() mcp::logger::Logger::getInstance().flush();

#define MCP_LOG_SHUTDOWN() \
    mcp::logger::Logger::getInstance().shutdown()

// ================================
// 日志记录宏定义
// ================================

/**
 * TRACE 级别日志宏
 * 使用示例: MCP_LOG_TRACE("这是一条trace日志: {}", value);
 */
#define MCP_LOG_TRACE(fmt, ...) \
    do { \
        auto logger = mcp::logger::Logger::getInstance().getLogger(); \
        if (logger) logger->trace("[{}:{}] " fmt, __FILE__, __LINE__, ##__VA_ARGS__); \
    } while(0)

/**
 * DEBUG 级别日志宏
 * 使用示例: MCP_LOG_DEBUG("调试信息: {}", debug_value);
 */
#define MCP_LOG_DEBUG(fmt, ...) \
    do { \
        auto logger = mcp::logger::Logger::getInstance().getLogger(); \
        if (logger) logger->debug("[{}:{}] " fmt, __FILE__, __LINE__, ##__VA_ARGS__); \
    } while(0)

/**
 * INFO 级别日志宏
 * 使用示例: MCP_LOG_INFO("程序启动成功");
 */
#define MCP_LOG_INFO(fmt, ...) \
    do { \
        auto logger = mcp::logger::Logger::getInstance().getLogger(); \
        if (logger) logger->info("[{}:{}] " fmt, __FILE__, __LINE__, ##__VA_ARGS__); \
    } while(0)

/**
 * WARN 级别日志宏
 * 使用示例: MCP_LOG_WARN("警告: 配置文件不存在，使用默认配置");
 */
#define MCP_LOG_WARN(fmt, ...) \
    do { \
        auto logger = mcp::logger::Logger::getInstance().getLogger(); \
        if (logger) logger->warn("[{}:{}] " fmt, __FILE__, __LINE__, ##__VA_ARGS__); \
    } while(0)

/**
 * ERROR 级别日志宏
 * 使用示例: MCP_LOG_ERROR("错误: 无法连接到服务器 {}", server_addr);
 */
#define MCP_LOG_ERROR(fmt, ...) \
    do { \
        auto logger = mcp::logger::Logger::getInstance().getLogger(); \
        if (logger) logger->error("[{}:{}] " fmt, __FILE__, __LINE__, ##__VA_ARGS__); \
    } while(0)

/**
 * CRITICAL 级别日志宏
 * 使用示例: MCP_LOG_CRITICAL("严重错误: 系统即将崩溃");
 */
#define MCP_LOG_CRITICAL(fmt, ...) \
    do { \
        auto logger = mcp::logger::Logger::getInstance().getLogger(); \
        if (logger) logger->critical("[{}:{}] " fmt, __FILE__, __LINE__, ##__VA_ARGS__); \
    } while(0)

// ================================
// 带位置信息的日志宏 (用于调试)
// ================================

/**
 * 带文件名和行号的DEBUG日志宏
 * 使用示例: MCP_LOG_DEBUG_LOC("在这里出现了问题: {}", error_msg);
 */
#define MCP_LOG_DEBUG_LOC(fmt, ...) \
    do { \
        auto logger = mcp::logger::Logger::getInstance().getLogger(); \
        if (logger) logger->debug("[{}:{}] " fmt, __FILE__, __LINE__, ##__VA_ARGS__); \
    } while(0)

/**
 * 带文件名和行号的ERROR日志宏
 * 使用示例: MCP_LOG_ERROR_LOC("错误发生在这里: {}", error_details);
 */
#define MCP_LOG_ERROR_LOC(fmt, ...) \
    do { \
        auto logger = mcp::logger::Logger::getInstance().getLogger(); \
        if (logger) logger->error("[{}:{}] " fmt, __FILE__, __LINE__, ##__VA_ARGS__); \
    } while(0)

// ================================
// 性能测试宏 (可选)
// ================================

/**
 * 函数执行时间测量宏
 * 使用示例: 在函数开始处添加 MCP_LOG_FUNC_TIMER();
 */
#define MCP_LOG_FUNC_TIMER() \
    struct FuncTimer { \
        std::chrono::steady_clock::time_point start; \
        const char* func_name; \
        FuncTimer(const char* name) : start(std::chrono::steady_clock::now()), func_name(name) {} \
        ~FuncTimer() { \
            auto end = std::chrono::steady_clock::now(); \
            auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start); \
            MCP_LOG_DEBUG("函数 {} 执行时间: {}μs", func_name, duration.count()); \
        } \
    } _func_timer(__FUNCTION__)

// ================================
// 条件日志宏
// ================================

/**
 * 条件DEBUG日志宏
 * 使用示例: MCP_LOG_DEBUG_IF(condition, "只有满足条件才记录: {}", value);
 */
#define MCP_LOG_DEBUG_IF(condition, ...) \
    do { \
        if (condition) { \
            auto logger = mcp::logger::Logger::getInstance().getLogger(); \
            if (logger) logger->debug(__VA_ARGS__); \
        } \
    } while(0)

/**
 * 条件ERROR日志宏
 * 使用示例: MCP_LOG_ERROR_IF(error_code != 0, "操作失败，错误码: {}", error_code);
 */
#define MCP_LOG_ERROR_IF(condition, ...) \
    do { \
        if (condition) { \
            auto logger = mcp::logger::Logger::getInstance().getLogger(); \
            if (logger) logger->error(__VA_ARGS__); \
        } \
    } while(0)
