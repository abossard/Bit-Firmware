#ifndef BIT_FIRMWARE_CONNECT4_H
#define BIT_FIRMWARE_CONNECT4_H

#include "GameEngine/Game.h"
#include "C4Data.h"

namespace Connect4Game {

class Connect4 : public Game {
public:
	explicit Connect4(Sprite& canvas);

protected:
	void onLoad() override;
	void onLoop(float deltaTime) override;
	void onRender(Sprite& canvas) override;
	void handleInput(const Input::Data& data) override;
	uint32_t getXP() const override;
	uint32_t getScore() const override;

private:
	C4::State state;
	C4::ButtonsSnapshot heldButtons;
	C4::ButtonsSnapshot justPressed;

	void playAudioEvents(const std::vector<C4::AudioEvent>& events);
	void drawState(Sprite& canvas) const;
	void drawBoard(Sprite& canvas) const;
	void drawHud(Sprite& canvas) const;
	void drawOverlay(Sprite& canvas) const;
	void drawPiece(Sprite& canvas, C4::Player player, int cx, int cy) const;
};

} // namespace Connect4Game

#endif // BIT_FIRMWARE_CONNECT4_H
