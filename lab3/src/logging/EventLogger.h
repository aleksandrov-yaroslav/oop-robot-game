#pragma once
#include <ctime>
#include <iomanip>
#include <sstream>
#include <string>
#include "logging/ILogger.h"

template <typename SinkPolicy>
class EventLogger : public ILogger {
private:
	SinkPolicy sink;
	int enabledMask;

	std::string levelToString(LogLevel level) const {
		switch (level) {
			case LogLevel::ProgramInfo: return "PROGRAM_INFO";
			case LogLevel::GameInfo: return "GAME_INFO";
			case LogLevel::ProgramError: return "PROGRAM_ERROR";
			case LogLevel::GameError: return "GAME_ERROR";
			default: return "UNKNOWN";
		}
	}

	std::string currentTimestamp() const {
		std::time_t now = std::time(nullptr);
		std::tm localTime{};
#ifdef _WIN32
		localtime_s(&localTime, &now);
#else
		localtime_r(&now, &localTime);
#endif
		std::ostringstream out;
		out << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S");
		return out.str();
	}

public:
	explicit EventLogger(int initialMask = 0) : enabledMask(initialMask) {}
	explicit EventLogger(SinkPolicy customSink, int initialMask = 0)
		: sink(std::move(customSink)), enabledMask(initialMask) {}

	void log(LogLevel level, const std::string& message) override {
		if (!isEnabled(level)) return;
		std::string line = "[" + currentTimestamp() + "] [" + levelToString(level) + "] " + message;
		sink.write(level, line);
	}

	void setEnabledMask(int mask) override { enabledMask = mask; }
	int getEnabledMask() const override { return enabledMask; }

	bool isEnabled(LogLevel level) const override {
		return (enabledMask & static_cast<int>(level)) != 0;
	}

	void toggleLevel(LogLevel level) override {
		enabledMask ^= static_cast<int>(level);
	}
};
