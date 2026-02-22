#include "C4Logic.h"

#include <algorithm>
#include <cstdlib>
#include <limits>
#include <utility>

namespace C4 {
namespace {

constexpr int MinimaxDepth = 5;

void addEvent(std::vector<AudioEvent>& events, AudioEvent event){
	events.push_back(event);
}

int difficultyBonus(Difficulty difficulty){
	switch(difficulty){
		case Difficulty::Easy: return 100;
		case Difficulty::Medium: return 150;
		case Difficulty::Hard: return 220;
		case Difficulty::Count:
		default: return 150;
	}
}

uint32_t nextSeed(uint32_t seed){
	return seed * 1664525u + 1013904223u;
}

int randomBounded(uint32_t& seed, int maxExclusive){
	if(maxExclusive <= 0){
		return 0;
	}

	seed = nextSeed(seed);
	return static_cast<int>((seed >> 8) % static_cast<uint32_t>(maxExclusive));
}

int findDropRow(const Board& board, int column){
	if(column < 0 || column >= BoardCols){
		return -1;
	}

	for(int row = BoardRows - 1; row >= 0; --row){
		if(board[boardIndex(row, column)] == Player::None){
			return row;
		}
	}

	return -1;
}

std::array<int, BoardCols> legalColumns(const Board& board, int& count){
	std::array<int, BoardCols> columns{};
	count = 0;
	for(int col = 0; col < BoardCols; ++col){
		if(findDropRow(board, col) >= 0){
			columns[count++] = col;
		}
	}
	return columns;
}

WinLine findWinLine(const Board& board, Player player){
	WinLine line{};
	if(player == Player::None){
		return line;
	}

	constexpr std::array<std::array<int, 2>, 4> Directions = {{
		{ 1, 0 },   // horizontal
		{ 0, 1 },   // vertical
		{ 1, 1 },   // down-right
		{ 1, -1 }   // up-right
	}};

	for(int row = 0; row < BoardRows; ++row){
		for(int col = 0; col < BoardCols; ++col){
			if(board[boardIndex(row, col)] != player){
				continue;
			}

			for(const auto& dir : Directions){
				const int dc = dir[0];
				const int dr = dir[1];
				const int endCol = col + dc * 3;
				const int endRow = row + dr * 3;
				if(endCol < 0 || endCol >= BoardCols || endRow < 0 || endRow >= BoardRows){
					continue;
				}

				bool allMatch = true;
				for(int i = 1; i < 4; ++i){
					const int testCol = col + dc * i;
					const int testRow = row + dr * i;
					if(board[boardIndex(testRow, testCol)] != player){
						allMatch = false;
						break;
					}
				}

				if(allMatch){
					line.active = true;
					for(int i = 0; i < 4; ++i){
						line.indices[i] = boardIndex(row + dr * i, col + dc * i);
					}
					return line;
				}
			}
		}
	}

	return line;
}

bool isWinningMove(const Board& board, int column, Player player){
	const int row = findDropRow(board, column);
	if(row < 0){
		return false;
	}

	auto next = board;
	next[boardIndex(row, column)] = player;
	return findWinLine(next, player).active;
}

int immediateWinningMove(const Board& board, Player player){
	int count = 0;
	const auto legal = legalColumns(board, count);
	for(int i = 0; i < count; ++i){
		if(isWinningMove(board, legal[i], player)){
			return legal[i];
		}
	}
	return -1;
}

int evaluateWindow(Player a, Player b, Player c, Player d, Player ai, Player human){
	int aiCount = 0;
	int humanCount = 0;
	int emptyCount = 0;

	const std::array<Player, 4> cells = { a, b, c, d };
	for(const auto cell : cells){
		if(cell == ai){
			aiCount++;
		}else if(cell == human){
			humanCount++;
		}else{
			emptyCount++;
		}
	}

	if(aiCount == 4){
		return 100000;
	}
	if(humanCount == 4){
		return -100000;
	}
	if(aiCount == 3 && emptyCount == 1){
		return 90;
	}
	if(aiCount == 2 && emptyCount == 2){
		return 14;
	}
	if(humanCount == 3 && emptyCount == 1){
		return -110;
	}
	if(humanCount == 2 && emptyCount == 2){
		return -16;
	}
	return 0;
}

int evaluateBoard(const Board& board, Player ai, Player human){
	int score = 0;

	for(int row = 0; row < BoardRows; ++row){
		const auto centerCell = board[boardIndex(row, BoardCols / 2)];
		if(centerCell == ai){
			score += 6;
		}else if(centerCell == human){
			score -= 6;
		}
	}

	for(int row = 0; row < BoardRows; ++row){
		for(int col = 0; col <= BoardCols - 4; ++col){
			score += evaluateWindow(
					board[boardIndex(row, col)],
					board[boardIndex(row, col + 1)],
					board[boardIndex(row, col + 2)],
					board[boardIndex(row, col + 3)],
					ai,
					human
			);
		}
	}

	for(int col = 0; col < BoardCols; ++col){
		for(int row = 0; row <= BoardRows - 4; ++row){
			score += evaluateWindow(
					board[boardIndex(row, col)],
					board[boardIndex(row + 1, col)],
					board[boardIndex(row + 2, col)],
					board[boardIndex(row + 3, col)],
					ai,
					human
			);
		}
	}

	for(int row = 0; row <= BoardRows - 4; ++row){
		for(int col = 0; col <= BoardCols - 4; ++col){
			score += evaluateWindow(
					board[boardIndex(row, col)],
					board[boardIndex(row + 1, col + 1)],
					board[boardIndex(row + 2, col + 2)],
					board[boardIndex(row + 3, col + 3)],
					ai,
					human
			);
		}
	}

	for(int row = 3; row < BoardRows; ++row){
		for(int col = 0; col <= BoardCols - 4; ++col){
			score += evaluateWindow(
					board[boardIndex(row, col)],
					board[boardIndex(row - 1, col + 1)],
					board[boardIndex(row - 2, col + 2)],
					board[boardIndex(row - 3, col + 3)],
					ai,
					human
			);
		}
	}

	return score;
}

int minimaxScore(const Board& board, int depth, bool maximizing, Player ai, Player human, int alpha, int beta){
	if(findWinLine(board, ai).active){
		return 100000 + depth;
	}
	if(findWinLine(board, human).active){
		return -100000 - depth;
	}

	int legalCount = 0;
	const auto legal = legalColumns(board, legalCount);
	if(depth == 0 || legalCount == 0){
		return evaluateBoard(board, ai, human);
	}

	if(maximizing){
		int best = std::numeric_limits<int>::min() / 2;
		for(int i = 0; i < legalCount; ++i){
			const int col = legal[i];
			const int row = findDropRow(board, col);
			Board next = board;
			next[boardIndex(row, col)] = ai;
			const int score = minimaxScore(next, depth - 1, false, ai, human, alpha, beta);
			best = std::max(best, score);
			alpha = std::max(alpha, best);
			if(alpha >= beta){
				break;
			}
		}
		return best;
	}

	int best = std::numeric_limits<int>::max() / 2;
	for(int i = 0; i < legalCount; ++i){
		const int col = legal[i];
		const int row = findDropRow(board, col);
		Board next = board;
		next[boardIndex(row, col)] = human;
		const int score = minimaxScore(next, depth - 1, true, ai, human, alpha, beta);
		best = std::min(best, score);
		beta = std::min(beta, best);
		if(alpha >= beta){
			break;
		}
	}
	return best;
}

int chooseRandomMove(const Board& board, uint32_t& seed){
	int legalCount = 0;
	const auto legal = legalColumns(board, legalCount);
	if(legalCount <= 0){
		return -1;
	}
	return legal[randomBounded(seed, legalCount)];
}

int chooseGreedyMove(const Board& board, Player ai, Player human){
	int legalCount = 0;
	const auto legal = legalColumns(board, legalCount);
	if(legalCount <= 0){
		return -1;
	}

	int bestCol = legal[0];
	int bestScore = std::numeric_limits<int>::min() / 2;
	int bestCenterDist = BoardCols;

	for(int i = 0; i < legalCount; ++i){
		const int col = legal[i];
		const int row = findDropRow(board, col);
		Board next = board;
		next[boardIndex(row, col)] = ai;
		const int score = evaluateBoard(next, ai, human);
		const int centerDist = std::abs(col - BoardCols / 2);

		if(score > bestScore || (score == bestScore && centerDist < bestCenterDist)){
			bestScore = score;
			bestCenterDist = centerDist;
			bestCol = col;
		}
	}

	return bestCol;
}

int chooseHardMove(const Board& board, Player ai, Player human){
	int legalCount = 0;
	const auto legal = legalColumns(board, legalCount);
	if(legalCount <= 0){
		return -1;
	}

	int bestCol = legal[0];
	int bestScore = std::numeric_limits<int>::min() / 2;
	int bestCenterDist = BoardCols;

	for(int i = 0; i < legalCount; ++i){
		const int col = legal[i];
		const int row = findDropRow(board, col);
		Board next = board;
		next[boardIndex(row, col)] = ai;
		const int score = minimaxScore(
				next,
				MinimaxDepth - 1,
				false,
				ai,
				human,
				std::numeric_limits<int>::min() / 2,
				std::numeric_limits<int>::max() / 2
		);
		const int centerDist = std::abs(col - BoardCols / 2);

		if(score > bestScore || (score == bestScore && centerDist < bestCenterDist)){
			bestScore = score;
			bestCenterDist = centerDist;
			bestCol = col;
		}
	}

	return bestCol;
}

int chooseAIMove(const State& state, uint32_t& seed){
	const Board& board = state.board;
	const int winNow = immediateWinningMove(board, Player::AI);
	if(winNow >= 0){
		return winNow;
	}

	const int blockNow = immediateWinningMove(board, Player::Human);

	switch(state.difficulty){
		case Difficulty::Easy: {
			if(blockNow >= 0 && randomBounded(seed, 100) < 55){
				return blockNow;
			}
			if(randomBounded(seed, 100) < 35){
				return chooseGreedyMove(board, Player::AI, Player::Human);
			}
			return chooseRandomMove(board, seed);
		}
		case Difficulty::Medium: {
			if(blockNow >= 0){
				return blockNow;
			}
			return chooseGreedyMove(board, Player::AI, Player::Human);
		}
		case Difficulty::Hard: {
			if(blockNow >= 0){
				return blockNow;
			}
			return chooseHardMove(board, Player::AI, Player::Human);
		}
		case Difficulty::Count:
		default:
			return chooseGreedyMove(board, Player::AI, Player::Human);
	}
}

void startDrop(State& state, int column, int row, Player player){
	state.drop.active = true;
	state.drop.column = column;
	state.drop.row = row;
	state.drop.player = player;
	state.drop.y = static_cast<float>(BoardTop - CellSize / 2);
	state.drop.targetY = static_cast<float>(rowCenterY(row));
}

void startRound(State& state){
	state.phase = Phase::Playing;
	state.board.fill(Player::None);
	state.cursorColumn = BoardCols / 2;
	state.turn = Player::Human;
	state.movesPlayed = 0;
	state.drop = {};
	state.aiTimerSec = 0.0f;
	state.outcome = RoundOutcome::None;
	state.winLine = {};
	state.blinkTimer = 0.0f;
}

void returnToTitle(State& state){
	state.phase = Phase::Title;
	state.board.fill(Player::None);
	state.turn = Player::Human;
	state.cursorColumn = BoardCols / 2;
	state.movesPlayed = 0;
	state.drop = {};
	state.aiTimerSec = 0.0f;
	state.outcome = RoundOutcome::None;
	state.winLine = {};
	state.blinkTimer = 0.0f;
}

Difficulty nextDifficulty(Difficulty current, int direction){
	const int count = static_cast<int>(Difficulty::Count);
	const int idx = static_cast<int>(current);
	const int next = (idx + direction + count) % count;
	return static_cast<Difficulty>(next);
}

} // namespace

State initialState(){
	State state{};
	state.board.fill(Player::None);
	return state;
}

StepResult step(
		const State& current,
		const ButtonsSnapshot& justPressed,
		const ButtonsSnapshot& heldButtons,
		float deltaTimeSec
){
	(void) heldButtons;
	State next = current;
	std::vector<AudioEvent> events;

	if(next.phase == Phase::RoundEnd){
		next.blinkTimer += deltaTimeSec;
	}

	switch(next.phase){
		case Phase::Title: {
			if(justPressed.left){
				next.difficulty = nextDifficulty(next.difficulty, -1);
				addEvent(events, AudioEvent::CursorMove);
			}
			if(justPressed.right){
				next.difficulty = nextDifficulty(next.difficulty, 1);
				addEvent(events, AudioEvent::CursorMove);
			}
			if(justPressed.action){
				next.score = 0;
				next.roundsWon = 0;
				startRound(next);
				addEvent(events, AudioEvent::StartRound);
			}
			break;
		}

		case Phase::Playing: {
			if(next.drop.active){
				next.drop.y = std::min(next.drop.targetY, next.drop.y + DropSpeed * deltaTimeSec);
				if(next.drop.y >= next.drop.targetY - 0.0001f){
					const int row = next.drop.row;
					const int col = next.drop.column;
					const Player placed = next.drop.player;
					next.drop.active = false;
					next.drop.player = Player::None;

					next.board[boardIndex(row, col)] = placed;
					next.movesPlayed++;

					const auto line = findWinLine(next.board, placed);
					if(line.active){
						next.phase = Phase::RoundEnd;
						next.winLine = line;
						if(placed == Player::Human){
							next.outcome = RoundOutcome::HumanWin;
							next.roundsWon++;
							next.score += difficultyBonus(next.difficulty);
							addEvent(events, AudioEvent::HumanWin);
						}else{
							next.outcome = RoundOutcome::AIWin;
							addEvent(events, AudioEvent::AIWin);
						}
					}else if(next.movesPlayed >= BoardRows * BoardCols){
						next.phase = Phase::RoundEnd;
						next.outcome = RoundOutcome::Draw;
						addEvent(events, AudioEvent::Draw);
					}else{
						next.turn = (placed == Player::Human) ? Player::AI : Player::Human;
						if(next.turn == Player::AI){
							next.aiTimerSec = AIThinkSeconds;
						}
					}
				}
				break;
			}

			if(next.turn == Player::Human){
				if(justPressed.left){
					next.cursorColumn = (next.cursorColumn + BoardCols - 1) % BoardCols;
					addEvent(events, AudioEvent::CursorMove);
				}
				if(justPressed.right){
					next.cursorColumn = (next.cursorColumn + 1) % BoardCols;
					addEvent(events, AudioEvent::CursorMove);
				}
				if(justPressed.action){
					const int row = findDropRow(next.board, next.cursorColumn);
					if(row < 0){
						addEvent(events, AudioEvent::InvalidMove);
					}else{
						startDrop(next, next.cursorColumn, row, Player::Human);
						addEvent(events, AudioEvent::DropPiece);
					}
				}
				if(justPressed.cancel){
					returnToTitle(next);
				}
			}else{
				next.aiTimerSec = std::max(0.0f, next.aiTimerSec - deltaTimeSec);
				if(next.aiTimerSec <= 0.0f){
					uint32_t seed = next.rngSeed;
					int column = chooseAIMove(next, seed);
					next.rngSeed = seed;

					if(column < 0){
						column = chooseGreedyMove(next.board, Player::AI, Player::Human);
					}

					const int row = findDropRow(next.board, column);
					if(row >= 0){
						next.cursorColumn = column;
						startDrop(next, column, row, Player::AI);
						addEvent(events, AudioEvent::DropPiece);
					}
				}

				if(justPressed.cancel){
					returnToTitle(next);
				}
			}
			break;
		}

		case Phase::RoundEnd: {
			if(justPressed.left){
				next.difficulty = nextDifficulty(next.difficulty, -1);
				addEvent(events, AudioEvent::CursorMove);
			}
			if(justPressed.right){
				next.difficulty = nextDifficulty(next.difficulty, 1);
				addEvent(events, AudioEvent::CursorMove);
			}
			if(justPressed.action){
				startRound(next);
				addEvent(events, AudioEvent::StartRound);
			}
			if(justPressed.cancel){
				returnToTitle(next);
			}
			break;
		}
	}

	return StepResult{
		.state = std::move(next),
		.events = std::move(events)
	};
}

} // namespace C4
