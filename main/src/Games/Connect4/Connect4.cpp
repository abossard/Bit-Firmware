#include "Connect4.h"

#include "C4Logic.h"

#include <algorithm>
#include <utility>

using namespace C4;

namespace Connect4Game {
namespace {

const char* difficultyLabel(Difficulty difficulty){
	switch(difficulty){
		case Difficulty::Easy: return "EASY";
		case Difficulty::Medium: return "MED";
		case Difficulty::Hard: return "HARD";
		case Difficulty::Count:
		default: return "MED";
	}
}

const char* outcomeLabel(RoundOutcome outcome){
	switch(outcome){
		case RoundOutcome::HumanWin: return "YOU WIN";
		case RoundOutcome::AIWin: return "AI WINS";
		case RoundOutcome::Draw: return "DRAW";
		case RoundOutcome::None:
		default: return "";
	}
}

} // namespace

Connect4::Connect4(Sprite& canvas) : Game(canvas, Games::Connect4, "/Games/Resistron", {}) {}

void Connect4::onLoad(){
	state = C4::initialState();
	heldButtons = {};
	justPressed = {};
}

void Connect4::handleInput(const Input::Data& data){
	const bool pressed = data.action == Input::Data::Press;
	auto setState = [&](bool& heldFlag, bool& justFlag){
		if(pressed){
			heldFlag = true;
			justFlag = true;
		}else{
			heldFlag = false;
		}
	};

	switch(data.btn){
		case Input::Left:
			setState(heldButtons.left, justPressed.left);
			break;
		case Input::Right:
			setState(heldButtons.right, justPressed.right);
			break;
		case Input::A:
			setState(heldButtons.action, justPressed.action);
			break;
		case Input::B:
			setState(heldButtons.cancel, justPressed.cancel);
			break;
		default:
			break;
	}
}

void Connect4::onLoop(float deltaTime){
	auto result = C4::step(state, justPressed, heldButtons, deltaTime);
	state = std::move(result.state);
	playAudioEvents(result.events);
	justPressed = {};
}

void Connect4::onRender(Sprite& canvas){
	drawState(canvas);
}

uint32_t Connect4::getXP() const {
	return std::min(state.score, 450);
}

uint32_t Connect4::getScore() const {
	return state.score;
}

void Connect4::playAudioEvents(const std::vector<C4::AudioEvent>& events){
	for(const auto& event : events){
		switch(event){
			case AudioEvent::CursorMove:
				audio.play({ { 500, 650, 16 } });
				break;
			case AudioEvent::DropPiece:
				audio.play({ { 560, 430, 24 }, { 430, 300, 24 } });
				break;
			case AudioEvent::InvalidMove:
				audio.play({ { 240, 180, 60 } });
				break;
			case AudioEvent::StartRound:
				audio.play({ { 500, 780, 36 } });
				break;
			case AudioEvent::HumanWin:
				audio.play({ { 600, 900, 40 }, { 900, 1200, 40 }, { 1200, 1500, 55 } });
				break;
			case AudioEvent::AIWin:
				audio.play({ { 600, 420, 50 }, { 420, 280, 80 } });
				break;
			case AudioEvent::Draw:
				audio.play({ { 700, 700, 30 }, { 640, 640, 30 }, { 700, 700, 30 } });
				break;
		}
	}
}

void Connect4::drawPiece(Sprite& canvas, C4::Player player, int cx, int cy) const {
	uint16_t fill = Palette::LightGray;
	uint16_t outline = Palette::White;
	if(player == Player::Human){
		fill = Palette::Red;
		outline = Palette::Orange;
	}else if(player == Player::AI){
		fill = Palette::Yellow;
		outline = Palette::White;
	}

	canvas.fillCircle(cx, cy, CellRadius, fill);
	canvas.drawCircle(cx, cy, CellRadius, outline);
	canvas.drawPixel(cx - 1, cy - 1, Palette::White);
}

void Connect4::drawBoard(Sprite& canvas) const {
	canvas.fillRect(BoardLeft - 3, BoardTop - 3, BoardWidth + 6, BoardHeight + 6, Palette::Blue);

	for(int row = 0; row < BoardRows; ++row){
		for(int col = 0; col < BoardCols; ++col){
			const int cx = columnCenterX(col);
			const int cy = rowCenterY(row);
			const auto cell = state.board[boardIndex(row, col)];

			if(cell == Player::None){
				canvas.fillCircle(cx, cy, CellRadius, Palette::DarkGray);
				canvas.drawCircle(cx, cy, CellRadius, Palette::Black);
			}else{
				drawPiece(canvas, cell, cx, cy);
			}
		}
	}

	const bool flashWin = state.phase == Phase::RoundEnd && state.winLine.active
			&& (static_cast<int>(state.blinkTimer * 6.0f) % 2 == 0);
	if(flashWin){
		for(const int idx : state.winLine.indices){
			if(idx < 0){
				continue;
			}
			const int row = idx / BoardCols;
			const int col = idx % BoardCols;
			canvas.drawCircle(columnCenterX(col), rowCenterY(row), CellRadius + 2, Palette::White);
		}
	}

	if(state.drop.active){
		const int cx = columnCenterX(state.drop.column);
		const int cy = static_cast<int>(state.drop.y);
		drawPiece(canvas, state.drop.player, cx, cy);
	}

	if(state.phase == Phase::Playing && state.turn == Player::Human && !state.drop.active){
		const int cx = columnCenterX(state.cursorColumn);
		const int topY = BoardTop - 8;
		canvas.fillTriangle(cx - 4, topY, cx + 4, topY, cx, topY + 5, Palette::White);
		canvas.drawLine(cx, topY + 6, cx, topY + 9, Palette::White);
	}
}

void Connect4::drawHud(Sprite& canvas) const {
	canvas.fillRect(0, 0, ScreenWidth, 14, Palette::Black);
	canvas.setTextColor(Palette::White);
	canvas.setTextSize(1);
	canvas.setCursor(2, 3);
	canvas.print(difficultyLabel(state.difficulty));

	canvas.setCursor(44, 3);
	canvas.print("W:");
	canvas.print(state.roundsWon);

	canvas.setCursor(90, 3);
	canvas.print("S:");
	canvas.print(state.score);
}

void Connect4::drawOverlay(Sprite& canvas) const {
	if(state.phase == Phase::Title){
		canvas.fillRect(10, 30, 108, 74, Palette::Black);
		canvas.drawRect(10, 30, 108, 74, Palette::Blue);
		canvas.setTextColor(Palette::White);
		canvas.setTextSize(1);
		canvas.setCursor(28, 40);
		canvas.print("CONNECT 4");
		canvas.setCursor(36, 57);
		canvas.print(difficultyLabel(state.difficulty));
		canvas.setCursor(18, 76);
		canvas.print("L/R LEVEL");
		canvas.setCursor(20, 90);
		canvas.print("A START");
		return;
	}

	if(state.phase == Phase::Playing && state.turn == Player::AI && !state.drop.active){
		canvas.fillRect(40, 110, 48, 12, Palette::Black);
		canvas.drawRect(40, 110, 48, 12, Palette::Blue);
		canvas.setTextColor(Palette::White);
		canvas.setCursor(48, 113);
		canvas.print("AI...");
		return;
	}

	if(state.phase == Phase::RoundEnd){
		const char* label = outcomeLabel(state.outcome);
		int labelX = 34;
		if(state.outcome == RoundOutcome::Draw){
			labelX = 50;
		}
		canvas.setTextColor(Palette::White);
		canvas.setCursor(labelX, 108);
		canvas.print(label);
		canvas.setCursor(16, 118);
		canvas.print("A NEXT  B MENU");
	}
}

void Connect4::drawState(Sprite& canvas) const {
	canvas.fillRect(0, 0, ScreenWidth, ScreenHeight, Palette::DarkBlue);
	drawHud(canvas);
	drawBoard(canvas);
	drawOverlay(canvas);
}

} // namespace Connect4Game
