#include "TowerDefense.h"

#include "TDLogic.h"
#include "Devices/Display.h"
#include "FS/SPIFFS.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace TD;

namespace TDGame {

TowerDefense::TowerDefense(Sprite& canvas) : Game(canvas, Games::TowerDefense, "/Games/Resistron", {}) {}

void TowerDefense::onLoad(){
state = TD::initialState();
heldButtons = {};
justPressed = {};
firstStrategyIcon = SPIFFS::open("/Games/Hertz/Arrow.raw");
strongestStrategyIcon = SPIFFS::open("/Games/Arte/aim.raw");
weakestStrategyIcon = SPIFFS::open("/Games/Common/heart.raw");
}

void TowerDefense::handleInput(const Input::Data& data){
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

void TowerDefense::onLoop(float deltaTime){
auto result = TD::step(state, justPressed, heldButtons, deltaTime);
state = std::move(result.state);
playAudioEvents(result.events);
justPressed = {};
}

uint32_t TowerDefense::getXP() const {
return std::min(state.score, 500);
}

uint32_t TowerDefense::getScore() const {
return state.score;
}

void TowerDefense::playAudioEvents(const std::vector<TD::AudioEvent>& events){
for(const auto& event : events){
switch(event){
case AudioEvent::CursorMove:
audio.play({ { 500, 650, 22 } });
break;
case AudioEvent::Accept:
audio.play({ { 500, 900, 40 } });
break;
case AudioEvent::Cancel:
audio.play({ { 500, 320, 45 } });
break;
case AudioEvent::PlaceTower:
audio.play({ { 450, 700, 35 }, { 700, 950, 35 } });
break;
case AudioEvent::UpgradeTower:
audio.play({ { 650, 1000, 40 }, { 1000, 1300, 50 } });
break;
case AudioEvent::SellTower:
audio.play({ { 800, 450, 45 }, { 450, 250, 55 } });
break;
case AudioEvent::StartWave:
audio.play({ { 900, 1200, 60 } });
break;
case AudioEvent::EnemyKilled:
audio.play({ { 240, 520, 28 } });
break;
case AudioEvent::EnemyLeaked:
audio.play({ { 520, 220, 90 } });
break;
case AudioEvent::WaveCleared:
audio.play({ { 700, 900, 45 }, { 900, 1200, 45 } });
break;
case AudioEvent::LevelCompleted:
audio.play({ { 620, 860, 60 }, { 860, 1180, 60 }, { 1180, 1460, 60 } });
break;
case AudioEvent::Victory:
audio.play({ { 700, 1050, 70 }, { 1050, 1450, 70 }, { 1450, 1800, 70 } });
break;
case AudioEvent::GameOver:
audio.play({ { 400, 280, 60 }, { 280, 140, 120 } });
break;
}
}
}

void TowerDefense::onRender(Sprite& canvas){
drawState(canvas);
}

void TowerDefense::drawTower(Sprite& canvas, TD::TowerKind kind, int tier, int sx, int sy) const {
const auto& stats = TD::towerStats()[static_cast<size_t>(kind)];
const uint16_t c = stats.color;

// Base
canvas.fillRect(sx + 2, sy + 11, 12, 3, Palette::DarkGray);

switch(kind){
case TowerKind::Arrow:
canvas.fillRect(sx + 6, sy + 4, 4, 7, c);
canvas.drawLine(sx + 8, sy + 2, sx + 11, sy + 6, c);
canvas.drawLine(sx + 8, sy + 2, sx + 5, sy + 6, c);
break;
case TowerKind::Cannon:
canvas.fillRect(sx + 4, sy + 5, 8, 6, c);
canvas.fillRect(sx + 10, sy + 6, 4, 2, c);
break;
case TowerKind::Magic:
canvas.fillRect(sx + 6, sy + 3, 4, 8, c);
canvas.drawLine(sx + 8, sy + 1, sx + 10, sy + 3, c);
canvas.drawLine(sx + 8, sy + 1, sx + 6, sy + 3, c);
break;
default:
break;
}

// Tier pips
for(int i = 0; i < tier; i++){
canvas.drawPixel(sx + 3 + i * 2, sy + 2, Palette::White);
}
}

void TowerDefense::drawEnemy(Sprite& canvas, const TD::EnemyEntity& enemy, float cameraX) const {
const int sx = static_cast<int>(enemy.x - cameraX - 5);
const int sy = static_cast<int>(enemy.y - 5);
if(sx < -12 || sx > TD::ScreenWidth + 12) return;

canvas.fillRect(sx, sy, 10, 10, enemy.color);
canvas.drawRect(sx, sy, 10, 10, Palette::Black);

if(enemy.slowTimer > 0.0f){
canvas.drawRect(sx - 1, sy - 1, 12, 12, Palette::Blue);
canvas.drawPixel(sx + 1, sy + 1, Palette::LightGray);
canvas.drawPixel(sx + 8, sy + 7, Palette::LightGray);
}

// eyes
canvas.drawPixel(sx + 3, sy + 3, Palette::Black);
canvas.drawPixel(sx + 6, sy + 3, Palette::Black);

// hp bar
const int hpW = 10;
const int greenW = std::max(1, enemy.hp * hpW / std::max(1, enemy.maxHp));
canvas.fillRect(sx, sy - 3, hpW, 2, Palette::Red);
canvas.fillRect(sx, sy - 3, greenW, 2, Palette::Green);
}

void TowerDefense::drawProjectile(Sprite& canvas, const TD::ProjectileEntity& projectile, float cameraX) const {
const int sx = static_cast<int>(projectile.x - cameraX);
const int sy = static_cast<int>(projectile.y);
const int psx = static_cast<int>(projectile.prevX - cameraX);
const int psy = static_cast<int>(projectile.prevY);
if(sx < -8 || sx > TD::ScreenWidth + 8) return;

uint16_t trail = Palette::DarkGray;
if(projectile.source == TowerKind::Arrow) trail = Palette::DarkGreen;
if(projectile.source == TowerKind::Cannon) trail = Palette::Brown;
if(projectile.source == TowerKind::Magic) trail = Palette::Indigo;
canvas.drawLine(psx, psy, sx, sy, trail);

if(projectile.source == TowerKind::Arrow){
canvas.drawLine(sx - 2, sy, sx + 2, sy, projectile.color);
canvas.drawPixel(sx + 3, sy, Palette::White);
}else if(projectile.source == TowerKind::Cannon){
canvas.fillCircle(sx, sy, 2, projectile.color);
canvas.drawPixel(sx - 1, sy - 1, Palette::White);
}else{
canvas.drawLine(sx - 2, sy, sx + 2, sy, projectile.color);
canvas.drawLine(sx, sy - 2, sx, sy + 2, projectile.color);
canvas.drawPixel(sx, sy, Palette::White);
}
}

void TowerDefense::drawTileMap(Sprite& canvas, const TD::DerivedLevelData& levelData) const {
const auto& level = TD::levelDefinitions()[state.levelIndex];
const int camX = static_cast<int>(state.cameraX);
const int startTileX = camX / TD::TileSize;
const int offsetX = camX % TD::TileSize;
const int visibleTiles = TD::ScreenWidth / TD::TileSize + 2;

for(int y = 0; y < TD::MapHeightTiles; y++){
for(int tx = 0; tx < visibleTiles; tx++){
const int x = startTileX + tx;
if(x < 0 || x >= TD::MapWidthTiles) continue;
const int sx = tx * TD::TileSize - offsetX;
const int sy = y * TD::TileSize;
const char c = level.rows[y][x];

uint16_t fill = Palette::DarkGreen;
if(c == '#' || c == 'S' || c == 'E') fill = Palette::Brown;
if(c == 's') fill = Palette::DarkGray;
canvas.fillRect(sx, sy, TD::TileSize, TD::TileSize, fill);

if(c == '#' || c == 'S' || c == 'E'){
canvas.drawRect(sx, sy, TD::TileSize, TD::TileSize, Palette::DarkGray);
}
if(c == 'S'){
canvas.fillRect(sx + 6, sy + 6, 4, 4, Palette::Green);
}
if(c == 'E'){
canvas.fillRect(sx + 5, sy + 5, 6, 6, Palette::Red);
}
if(c == 's'){
canvas.drawRect(sx + 3, sy + 3, 10, 10, Palette::LightGray);
}
}
}

// GO buttons (buy positions edges)
if(state.phase == Phase::Buy){
const auto& buyPositions = levelData.buyPositions;
if(!buyPositions.empty()){
const auto& leftGo = buyPositions.front();
const auto& rightGo = buyPositions.back();
auto drawGo = [&](const TD::BuyPosition& p, bool selected){
const int gx = p.tile.x * TD::TileSize - camX;
const int gy = p.tile.y * TD::TileSize;
const bool enabled = !state.towers.empty();
const uint16_t bc = selected ? Palette::Yellow : (enabled ? Palette::Blue : Palette::DarkGray);
canvas.drawRect(gx + 2, gy + 2, 12, 12, bc);
canvas.drawRect(gx + 3, gy + 3, 10, 10, bc);
canvas.drawLine(gx + 6, gy + 5, gx + 10, gy + 8, bc);
canvas.drawLine(gx + 6, gy + 11, gx + 10, gy + 8, bc);
};
drawGo(leftGo, state.cursorIndex == 0 && state.menuKind == MenuKind::None);
drawGo(rightGo, state.cursorIndex == static_cast<int>(buyPositions.size()) - 1 && state.menuKind == MenuKind::None);
}
}

// Towers
for(const auto& tower : state.towers){
if(tower.slotIndex < 0 || tower.slotIndex >= static_cast<int>(levelData.slotTiles.size())) continue;
const auto& slot = levelData.slotTiles[tower.slotIndex];
const int sx = slot.x * TD::TileSize - camX;
const int sy = slot.y * TD::TileSize;
if(sx < -TD::TileSize || sx > TD::ScreenWidth) continue;
drawTower(canvas, tower.kind, tower.tier, sx, sy);
}

// Range preview when selecting slot.
if(state.phase == Phase::Buy && state.cursorIndex >= 0 && state.cursorIndex < static_cast<int>(levelData.buyPositions.size())){
const auto& selected = levelData.buyPositions[state.cursorIndex];
if(selected.kind == BuyPositionKind::Slot){
const int sx = selected.tile.x * TD::TileSize - camX;
const int sy = selected.tile.y * TD::TileSize;

int towerIndex = -1;
for(size_t i = 0; i < state.towers.size(); i++){
if(state.towers[i].slotIndex == selected.slotIndex){
towerIndex = static_cast<int>(i);
break;
}
}

float range = 0;
uint16_t rc = Palette::LightGray;
if(state.menuKind == MenuKind::Build){
const auto kind = static_cast<TowerKind>(state.menuSelection);
range = TD::towerStats()[static_cast<size_t>(kind)].range[0];
rc = TD::towerStats()[static_cast<size_t>(kind)].color;
}else if(towerIndex >= 0){
const auto& tw = state.towers[towerIndex];
range = TD::towerStats()[static_cast<size_t>(tw.kind)].range[tw.tier];
rc = TD::towerStats()[static_cast<size_t>(tw.kind)].color;
}

if(range > 0){
const int cx = sx + TD::TileSize / 2;
const int cy = sy + TD::TileSize / 2;
canvas.drawCircle(cx, cy, static_cast<int>(range), rc);
}
}
}

// Enemies
for(const auto& enemy : state.enemies){
drawEnemy(canvas, enemy, state.cameraX);
}

// Projectiles
for(const auto& projectile : state.projectiles){
drawProjectile(canvas, projectile, state.cameraX);
}

// Impact effects
for(const auto& fx : state.impactEffects){
const int sx = static_cast<int>(fx.x - state.cameraX);
const int sy = static_cast<int>(fx.y);
if(sx < -24 || sx > TD::ScreenWidth + 24) continue;
float duration = fx.duration;
if(duration < 0.001f){
duration = 0.001f;
}
float t = fx.timer / duration;
if(t < 0.0f){
t = 0.0f;
}else if(t > 1.0f){
t = 1.0f;
}
int outer = static_cast<int>(fx.radius * (1.0f - 0.5f * t));
if(outer < 2){
outer = 2;
}
int inner = outer - 5;
if(inner < 1){
inner = 1;
}
canvas.drawCircle(sx, sy, outer, fx.color);
canvas.drawCircle(sx, sy, inner, Palette::Yellow);
}

// Cursor highlight in buy phase when menu closed.
if(state.phase == Phase::Buy && state.menuKind == MenuKind::None
&& state.cursorIndex >= 0 && state.cursorIndex < static_cast<int>(levelData.buyPositions.size())){
const auto& selected = levelData.buyPositions[state.cursorIndex];
const int sx = selected.tile.x * TD::TileSize - camX;
const int sy = selected.tile.y * TD::TileSize;
canvas.drawRect(sx + 1, sy + 1, TD::TileSize - 2, TD::TileSize - 2, Palette::Yellow);
}

// Scroll arrows
if(state.cameraX > 0.5f){
canvas.drawLine(2, 64, 8, 60, Palette::White);
canvas.drawLine(2, 64, 8, 68, Palette::White);
}
if(state.cameraX < TD::WorldWidth - TD::ScreenWidth - 0.5f){
canvas.drawLine(TD::ScreenWidth - 3, 64, TD::ScreenWidth - 9, 60, Palette::White);
canvas.drawLine(TD::ScreenWidth - 3, 64, TD::ScreenWidth - 9, 68, Palette::White);
}
}

void TowerDefense::drawHud(Sprite& canvas) const {
canvas.fillRect(0, 0, TD::ScreenWidth, 12, Palette::DarkBlue);

// Coin icon + gold
canvas.fillCircle(6, 6, 3, Palette::Yellow);
canvas.drawCircle(6, 6, 3, Palette::Orange);
canvas.setTextColor(Palette::White);
canvas.setTextSize(1);
canvas.setCursor(12, 2);
canvas.print(state.gold);

// Heart icon + lives
canvas.fillCircle(46, 5, 2, Palette::Red);
canvas.fillCircle(50, 5, 2, Palette::Red);
canvas.fillTriangle(44, 6, 52, 6, 48, 11, Palette::Red);
canvas.setCursor(56, 2);
canvas.print(state.lives);

// Flag icon + level/wave
canvas.fillRect(82, 2, 1, 8, Palette::LightGray);
canvas.fillTriangle(83, 2, 89, 4, 83, 6, Palette::White);
canvas.setCursor(92, 2);
char buf[32];
snprintf(buf, sizeof(buf), "%d-%d", state.levelIndex + 1, state.waveIndex + 1);
canvas.print(buf);
}

void TowerDefense::drawStrategyIcon(Sprite& canvas, TD::TargetStrategy strategy, int x, int y) const {
	switch(strategy){
	case TargetStrategy::First:
		if(firstStrategyIcon){
			Display::drawFile(canvas, firstStrategyIcon, x + 3, y + 6, 5, 7, 1, TFT_TRANSPARENT);
		}else{
			canvas.drawLine(x + 3, y + 9, x + 9, y + 9, Palette::White);
			canvas.drawLine(x + 7, y + 7, x + 9, y + 9, Palette::White);
			canvas.drawLine(x + 7, y + 11, x + 9, y + 9, Palette::White);
		}
		canvas.drawLine(x + 12, y + 9, x + 20, y + 9, Palette::White);
		break;
	case TargetStrategy::Strongest:
		if(strongestStrategyIcon){
			Display::drawFile(canvas, strongestStrategyIcon, x + 1, y + 1, 19, 19, 1, TFT_TRANSPARENT);
		}else{
			canvas.drawCircle(x + 10, y + 10, 6, Palette::White);
			canvas.drawLine(x + 10, y + 2, x + 10, y + 18, Palette::White);
			canvas.drawLine(x + 2, y + 10, x + 18, y + 10, Palette::White);
		}
		canvas.drawLine(x + 24, y + 10, x + 30, y + 10, Palette::White);
		canvas.drawLine(x + 27, y + 7, x + 27, y + 13, Palette::White);
		break;
	case TargetStrategy::Weakest:
		if(weakestStrategyIcon){
			Display::drawFile(canvas, weakestStrategyIcon, x + 2, y + 6, 9, 8, 1, TFT_TRANSPARENT);
		}else{
			canvas.fillCircle(x + 4, y + 8, 2, Palette::Red);
			canvas.fillCircle(x + 8, y + 8, 2, Palette::Red);
			canvas.fillTriangle(x + 2, y + 9, x + 10, y + 9, x + 6, y + 14, Palette::Red);
		}
		canvas.drawLine(x + 14, y + 10, x + 22, y + 10, Palette::White);
		break;
	}
}

void TowerDefense::drawOverlay(Sprite& canvas, const TD::DerivedLevelData& levelData) const {
if(state.phase == Phase::Title){
canvas.fillRect(14, 34, 100, 60, Palette::DarkBlue);
canvas.drawRect(14, 34, 100, 60, Palette::Blue);
drawTower(canvas, TowerKind::Arrow, 2, 22, 48);
drawTower(canvas, TowerKind::Cannon, 2, 54, 48);
drawTower(canvas, TowerKind::Magic, 2, 86, 48);
canvas.setTextColor(Palette::White);
canvas.setTextSize(1);
canvas.setCursor(32, 40);
canvas.print("TOWER DEF");
canvas.setCursor(36, 78);
canvas.print("A START");
return;
}

if(state.phase == Phase::Buy){
constexpr int OverlayHeight = 22;
const int barY = TD::ScreenHeight - OverlayHeight;
canvas.fillRect(0, barY, TD::ScreenWidth, OverlayHeight, Palette::Black);

if(state.menuKind == MenuKind::Build){
for(int i = 0; i < static_cast<int>(TowerKind::Count); i++){
const int bx = 2 + i * 42;
const bool selected = i == state.menuSelection;
canvas.drawRect(bx, barY + 1, 40, 20, selected ? Palette::Yellow : Palette::DarkGray);
drawTower(canvas, static_cast<TowerKind>(i), 0, bx + 2, barY + 3);
canvas.setTextColor(Palette::White);
canvas.setCursor(bx + 18, barY + 7);
canvas.print(TD::towerStats()[i].baseCost);
}
}else if(state.menuKind == MenuKind::Tower
&& state.cursorIndex >= 0 && state.cursorIndex < static_cast<int>(levelData.buyPositions.size())){
const auto& buyPos = levelData.buyPositions[state.cursorIndex];
int towerIndex = -1;
for(size_t i = 0; i < state.towers.size(); i++){
if(state.towers[i].slotIndex == buyPos.slotIndex){
towerIndex = static_cast<int>(i);
break;
}
}

if(towerIndex >= 0){
const auto& tw = state.towers[towerIndex];
const auto& st = TD::towerStats()[static_cast<size_t>(tw.kind)];
const int upgCost = (tw.tier < 2) ? st.upgradeCost[tw.tier] : 0;
const int sellGold = static_cast<int>(std::lround(tw.investedGold * TD::SellRefundRatio));

const bool upSel = state.menuSelection == static_cast<int>(TowerMenuAction::Upgrade);
const bool stratSel = state.menuSelection == static_cast<int>(TowerMenuAction::Target);
const bool sellSel = state.menuSelection == static_cast<int>(TowerMenuAction::Sell);

canvas.drawRect(2, barY + 1, 40, 20, upSel ? Palette::Yellow : Palette::DarkGray);
canvas.drawLine(8, barY + 14, 12, barY + 10, Palette::Blue);
canvas.drawLine(12, barY + 10, 16, barY + 14, Palette::Blue);
canvas.setTextColor(tw.tier < 2 ? Palette::White : Palette::DarkGray);
canvas.setCursor(20, barY + 7);
if(tw.tier < 2){
canvas.print(upgCost);
}else{
canvas.print("MAX");
}

canvas.drawRect(44, barY + 1, 40, 20, stratSel ? Palette::Yellow : Palette::DarkGray);
drawStrategyIcon(canvas, tw.strategy, 47, barY + 1);

canvas.drawRect(86, barY + 1, 40, 20, sellSel ? Palette::Yellow : Palette::DarkGray);
canvas.fillCircle(92, barY + 10, 3, Palette::Yellow);
canvas.setTextColor(Palette::White);
canvas.setCursor(100, barY + 7);
canvas.print(sellGold);
}
}else{
bool onGoMarker = false;
if(state.cursorIndex >= 0 && state.cursorIndex < static_cast<int>(levelData.buyPositions.size())){
const auto& selected = levelData.buyPositions[state.cursorIndex];
onGoMarker = selected.kind == BuyPositionKind::GoLeft || selected.kind == BuyPositionKind::GoRight;
}

if(onGoMarker){
if(state.towers.empty()){
canvas.setTextColor(Palette::LightGray);
canvas.setCursor(8, barY + 3);
canvas.print("PLACE TOWER FIRST");
canvas.setCursor(12, barY + 13);
canvas.print("L/R TO A SLOT");
}else{
canvas.setTextColor(Palette::White);
canvas.setCursor(24, barY + 3);
canvas.print("START ROUND");
canvas.setCursor(34, barY + 13);
canvas.print("A START");
}
}else{
canvas.setTextColor(Palette::LightGray);
canvas.setCursor(8, barY + 3);
canvas.print("L/R MOVE CURSOR");
canvas.setCursor(12, barY + 13);
canvas.print("A OPEN MENU");
}
}
}

if(state.phase == Phase::LevelComplete){
canvas.fillRect(16, 44, 96, 40, Palette::DarkBlue);
canvas.drawRect(16, 44, 96, 40, Palette::Green);
canvas.setTextColor(Palette::White);
canvas.setCursor(26, 52);
canvas.print("LEVEL CLEAR");
canvas.setCursor(28, 68);
canvas.print("A NEXT");
}

if(state.phase == Phase::Victory){
canvas.fillRect(20, 44, 88, 40, Palette::DarkBlue);
canvas.drawRect(20, 44, 88, 40, Palette::Yellow);
canvas.setTextColor(Palette::White);
canvas.setCursor(38, 52);
canvas.print("VICTORY");
canvas.setCursor(28, 68);
canvas.print("A RESTART");
}

if(state.phase == Phase::GameOver){
canvas.fillRect(20, 44, 88, 40, Palette::DarkBlue);
canvas.drawRect(20, 44, 88, 40, Palette::Red);
canvas.setTextColor(Palette::White);
canvas.setCursor(34, 52);
canvas.print("GAME OVER");
canvas.setCursor(28, 68);
canvas.print("A RESTART");
}
}

void TowerDefense::drawState(Sprite& canvas) const {
const auto& levelData = TD::derivedLevelData(state.levelIndex);
drawTileMap(canvas, levelData);
drawHud(canvas);
drawOverlay(canvas, levelData);
}

} // namespace TDGame
