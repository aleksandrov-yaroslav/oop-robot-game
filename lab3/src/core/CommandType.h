#pragma once

// Slot1..Slot4 и Item1..Item4 обязаны идти подряд (по четыре): PlayerController вычисляет номер
// способности и предмета по разности значений.
enum class CommandType {
	None, Close, Left, Right, Up, Down, EndTurn, Confirm, Cancel, CycleView,
	Slot1, Slot2, Slot3, Slot4,
	Item1, Item2, Item3, Item4,
	SaveGame, LoadGame, OpenMenu
};
