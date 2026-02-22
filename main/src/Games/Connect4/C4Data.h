#ifndef BIT_FIRMWARE_C4DATA_H
#define BIT_FIRMWARE_C4DATA_H

#include <array>
#include <cstdint>
#include <vector>

namespace C4 {

constexpr int ScreenWidth = 128;
constexpr int ScreenHeight = 128;

constexpr int BoardCols = 7;
constexpr int BoardRows = 6;
constexpr int CellSize = 14;
constexpr int BoardLeft = (ScreenWidth - BoardCols * CellSize) / 2;
constexpr int BoardTop = 22;
constexpr int BoardWidth = BoardCols * CellSize;
constexpr int BoardHeight = BoardRows * CellSize;
constexpr int CellRadius = 5;

constexpr float DropSpeed = 220.0f;
constexpr float AIThinkSeconds = 0.35f;

constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b){
	return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

namespace Palette {
inline constexpr uint16_t Black = rgb565(0x00, 0x00, 0x00);
inline constexpr uint16_t DarkBlue = rgb565(0x1D, 0x2B, 0x53);
inline constexpr uint16_t Blue = rgb565(0x29, 0xAD, 0xFF);
inline constexpr uint16_t DarkGray = rgb565(0x5F, 0x57, 0x4F);
inline constexpr uint16_t LightGray = rgb565(0xC2, 0xC3, 0xC7);
inline constexpr uint16_t White = rgb565(0xFF, 0xF1, 0xE8);
inline constexpr uint16_t Red = rgb565(0xFF, 0x00, 0x4D);
inline constexpr uint16_t Yellow = rgb565(0xFF, 0xEC, 0x27);
inline constexpr uint16_t Green = rgb565(0x00, 0xE4, 0x36);
inline constexpr uint16_t Orange = rgb565(0xFF, 0xA3, 0x00);
} // namespace Palette

struct ButtonsSnapshot {
	bool left = false;
	bool right = false;
	bool action = false;
	bool cancel = false;
};

enum class Phase : uint8_t {
	Title,
	Playing,
	RoundEnd
};

enum class Player : uint8_t {
	None,
	Human,
	AI
};

enum class Difficulty : uint8_t {
	Easy,
	Medium,
	Hard,
	Count
};

enum class RoundOutcome : uint8_t {
	None,
	HumanWin,
	AIWin,
	Draw
};

enum class AudioEvent : uint8_t {
	CursorMove,
	DropPiece,
	InvalidMove,
	StartRound,
	HumanWin,
	AIWin,
	Draw
};

using Board = std::array<Player, BoardRows * BoardCols>;

struct DropAnimation {
	bool active = false;
	int column = 0;
	int row = 0;
	Player player = Player::None;
	float y = 0.0f;
	float targetY = 0.0f;
};

struct WinLine {
	bool active = false;
	std::array<int, 4> indices{ -1, -1, -1, -1 };
};

struct State {
	Phase phase = Phase::Title;
	Difficulty difficulty = Difficulty::Medium;
	Board board{};
	int cursorColumn = BoardCols / 2;
	Player turn = Player::Human;
	int movesPlayed = 0;
	DropAnimation drop{};
	float aiTimerSec = 0.0f;
	RoundOutcome outcome = RoundOutcome::None;
	WinLine winLine{};
	float blinkTimer = 0.0f;
	uint32_t rngSeed = 0xC0FFEEu;
	int score = 0;
	int roundsWon = 0;
};

struct StepResult {
	State state;
	std::vector<AudioEvent> events;
};

constexpr int boardIndex(int row, int col){
	return row * BoardCols + col;
}

constexpr int columnCenterX(int col){
	return BoardLeft + col * CellSize + CellSize / 2;
}

constexpr int rowCenterY(int row){
	return BoardTop + row * CellSize + CellSize / 2;
}

} // namespace C4

#endif // BIT_FIRMWARE_C4DATA_H
