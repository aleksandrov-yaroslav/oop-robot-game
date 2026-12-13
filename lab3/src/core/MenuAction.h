#pragma once

enum class MenuAction {
	None, Close,
	StartFixed, StartRandom, StartEndless, LoadGame,
	CycleDifficulty, CycleVisualStyle, CycleLogSink,
	ToggleProgramInfo, ToggleGameInfo, ToggleProgramError, ToggleGameError,
	Confirm
};
