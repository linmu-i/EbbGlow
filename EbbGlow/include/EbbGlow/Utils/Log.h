#pragma once

#include <cstdint>
#include <format>
#include <string>
#include <string_view>

namespace ebbglow::utils
{
	enum class LogLevel : uint8_t
	{
		Debug = 0,
		Info = 1,
		Warning = 2,
		Error = 3
	};

	void SetLogLevel(LogLevel level) noexcept;
	LogLevel GetLogLevel() noexcept;

	// 输出一条已经格式化好的日志（不解析格式串，可包含任意花括号）
	void WriteLog(LogLevel level, std::string_view text);

	// 按 std::format 语法格式化后输出
	template<typename ...Args>
	void PrintLog(LogLevel level, std::string_view logTextFormat, Args ...args)
	{
		if (static_cast<uint8_t>(level) < static_cast<uint8_t>(GetLogLevel())) return;

		std::string logText;
		try
		{
			logText = std::vformat(logTextFormat, std::make_format_args(args...));
		}
		catch (...)
		{
			logText = "Log formatting error. ";
			logText += logTextFormat;
		}
		WriteLog(level, logText);
	}
}
