#include <EbbGlow/Utils/Log.h>

#include <raylib.h>

#include <chrono>

namespace ebbglow::utils
{
	namespace
	{
		constexpr int ToRaylibLogLevel(LogLevel level) noexcept
		{
			switch (level)
			{
			case LogLevel::Debug: return LOG_DEBUG;
			case LogLevel::Info: return LOG_INFO;
			case LogLevel::Warning: return LOG_WARNING;
			case LogLevel::Error: return LOG_ERROR;
			}
			return LOG_INFO;
		}

		LogLevel& GetLogLevelData() noexcept
		{
			static LogLevel level = LogLevel::Info;
			return level;
		}
	}

	LogLevel GetLogLevel() noexcept
	{
		return GetLogLevelData();
	}

	void SetLogLevel(LogLevel level) noexcept
	{
		GetLogLevelData() = level;
		// 自定义 Filter 和 raylib 的 Filter 保持一致，否则 Debug 日志会在 TraceLog 里面被丢掉
		SetTraceLogLevel(ToRaylibLogLevel(level));
	}

	void WriteLog(LogLevel level, std::string_view text)
	{
		if (static_cast<uint8_t>(level) < static_cast<uint8_t>(GetLogLevelData())) return;

		std::string timeStr;
		try
		{
			auto time = std::chrono::system_clock::now();
			auto msTime = std::chrono::time_point_cast<std::chrono::milliseconds>(time);
			static const auto* tz = std::chrono::locate_zone("Asia/Shanghai");
			auto zt = std::chrono::zoned_time{ tz, msTime };
			timeStr = std::vformat("[{:%Y-%m-%dT%H:%M:%S%z}] ", std::make_format_args(zt));
		}
		catch (...)
		{
			timeStr = "[time] ";
		}

		std::string line;
		line.reserve(timeStr.size() + text.size());
		line += timeStr;
		line += text;

		// 用 "%s" 转发，消息里的 '%' 不会被解释为格式符；等级前缀和时间由 raylib / 这里各自负责
		TraceLog(ToRaylibLogLevel(level), "%s", line.c_str());
	}
}
