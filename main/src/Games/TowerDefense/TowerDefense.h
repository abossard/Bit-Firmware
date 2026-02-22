#ifndef BIT_FIRMWARE_TOWERDEFENSE_H
#define BIT_FIRMWARE_TOWERDEFENSE_H

#include "GameEngine/Game.h"
#include "TDData.h"
#include "FS/File.h"

namespace TDGame {

class TowerDefense : public Game {
public:
explicit TowerDefense(Sprite& canvas);

protected:
void onLoad() override;
void onLoop(float deltaTime) override;
void onRender(Sprite& canvas) override;
void handleInput(const Input::Data& data) override;
uint32_t getXP() const override;
uint32_t getScore() const override;

private:
TD::State state;
TD::ButtonsSnapshot heldButtons;
TD::ButtonsSnapshot justPressed;

void playAudioEvents(const std::vector<TD::AudioEvent>& events);

void drawState(Sprite& canvas) const;
void drawTileMap(Sprite& canvas, const TD::DerivedLevelData& levelData) const;
void drawTower(Sprite& canvas, TD::TowerKind kind, int tier, int sx, int sy) const;
void drawEnemy(Sprite& canvas, const TD::EnemyEntity& enemy, float cameraX) const;
	void drawProjectile(Sprite& canvas, const TD::ProjectileEntity& projectile, float cameraX) const;
	void drawHud(Sprite& canvas) const;
	void drawOverlay(Sprite& canvas, const TD::DerivedLevelData& levelData) const;
	void drawStrategyIcon(Sprite& canvas, TD::TargetStrategy strategy, int x, int y) const;

	File firstStrategyIcon;
	File strongestStrategyIcon;
	File weakestStrategyIcon;
};

} // namespace TDGame

#endif // BIT_FIRMWARE_TOWERDEFENSE_H
