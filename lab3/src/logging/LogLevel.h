#pragma once

enum class LogLevel {
	ProgramInfo = 1 << 0,
	GameInfo = 1 << 1,
	ProgramError = 1 << 2,
	GameError = 1 << 3
};
