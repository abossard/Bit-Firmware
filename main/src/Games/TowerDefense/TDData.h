#ifndef BIT_FIRMWARE_TDDATA_H
#define BIT_FIRMWARE_TDDATA_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace TD {

constexpr int ScreenWidth = 128;
constexpr int ScreenHeight = 128;

constexpr int TileSize = 16;
constexpr int MapWidthTiles = 20;
constexpr int MapHeightTiles = 8;
constexpr int WorldWidth = MapWidthTiles * TileSize;   // 320
constexpr int WorldHeight = MapHeightTiles * TileSize; // 128

constexpr int LevelsCount = 3;
constexpr int WavesPerLevel = 5;
constexpr int MaxWaveEntries = 4;
constexpr int StartingGold = 30;
constexpr int StartingLives = 10;

constexpr float SellRefundRatio = 0.60f;
constexpr float BuyCameraLerp = 10.0f;
constexpr float BattleScrollSpeed = 120.0f;
constexpr float ProjectileHitRadius = 10.0f;
constexpr float MagicSlowDuration = 1.2f;
constexpr float MagicSlowMultiplier = 0.60f;
constexpr float CannonSplashRadius = 18.0f;
constexpr float CannonSplashFxDuration = 0.20f;

constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b){
	return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

namespace Palette {
inline constexpr uint16_t Black = rgb565(0x00, 0x00, 0x00);
inline constexpr uint16_t DarkBlue = rgb565(0x1D, 0x2B, 0x53);
inline constexpr uint16_t DarkPurple = rgb565(0x7E, 0x25, 0x53);
inline constexpr uint16_t DarkGreen = rgb565(0x00, 0x87, 0x51);
inline constexpr uint16_t Brown = rgb565(0xAB, 0x52, 0x36);
inline constexpr uint16_t DarkGray = rgb565(0x5F, 0x57, 0x4F);
inline constexpr uint16_t LightGray = rgb565(0xC2, 0xC3, 0xC7);
inline constexpr uint16_t White = rgb565(0xFF, 0xF1, 0xE8);
inline constexpr uint16_t Red = rgb565(0xFF, 0x00, 0x4D);
inline constexpr uint16_t Orange = rgb565(0xFF, 0xA3, 0x00);
inline constexpr uint16_t Yellow = rgb565(0xFF, 0xEC, 0x27);
inline constexpr uint16_t Green = rgb565(0x00, 0xE4, 0x36);
inline constexpr uint16_t Blue = rgb565(0x29, 0xAD, 0xFF);
inline constexpr uint16_t Indigo = rgb565(0x83, 0x76, 0x9C);
inline constexpr uint16_t Pink = rgb565(0xFF, 0x77, 0xA8);
inline constexpr uint16_t Peach = rgb565(0xFF, 0xCC, 0xAA);
} // namespace Palette

struct ButtonsSnapshot {
	bool left = false;
	bool right = false;
	bool action = false;
	bool cancel = false;
};

enum class Phase : uint8_t {
	Title,
	Buy,
	Battle,
	LevelComplete,
	Victory,
	GameOver
};

enum class TileKind : uint8_t {
	Grass,
	Path,
	Slot,
	Start,
	End
};

enum class BuyPositionKind : uint8_t {
	Slot,
	GoLeft,
	GoRight
};

enum class MenuKind : uint8_t {
	None,
	Build,
	Tower
};

enum class TowerKind : uint8_t {
	Arrow,
	Cannon,
	Magic,
	Count
};

enum class TowerMenuAction : uint8_t {
	Upgrade,
	Target,
	Sell
};

enum class TargetStrategy : uint8_t {
	First,
	Strongest,
	Weakest
};

enum class AudioEvent : uint8_t {
	CursorMove,
	Accept,
	Cancel,
	PlaceTower,
	UpgradeTower,
	SellTower,
	StartWave,
	EnemyKilled,
	EnemyLeaked,
	WaveCleared,
	LevelCompleted,
	Victory,
	GameOver
};

struct PointI {
	int x = 0;
	int y = 0;
};

struct PointF {
	float x = 0;
	float y = 0;
};

struct SpawnEntry {
	int count = 0;
	int hp = 1;
	float speed = 20.0f;
	int reward = 1;
	uint16_t color = Palette::Yellow;
	float delay = 0.8f;
};

struct WaveDefinition {
	std::array<SpawnEntry, MaxWaveEntries> entries{};
	int entryCount = 0;
};

struct LevelDefinition {
	std::array<const char*, MapHeightTiles> rows{};
	std::array<WaveDefinition, WavesPerLevel> waves{};
};

struct TowerStats {
	int baseCost = 10;
	std::array<int, 3> damage{ 1, 2, 3 };
	std::array<float, 3> range{ 48.0f, 56.0f, 64.0f };
	std::array<float, 3> fireRate{ 1.0f, 1.2f, 1.4f };
	std::array<int, 2> upgradeCost{ 8, 12 };
	uint16_t color = Palette::Green;
};

struct BuyPosition {
	BuyPositionKind kind = BuyPositionKind::Slot;
	int slotIndex = -1;
	PointI tile{};
};

struct TowerEntity {
	TowerKind kind = TowerKind::Arrow;
	int slotIndex = -1;
	int tier = 0; // 0..2
	float cooldown = 0.0f;
	int investedGold = 0;
	TargetStrategy strategy = TargetStrategy::First;
};

struct EnemyEntity {
	float x = 0;
	float y = 0;
	int hp = 1;
	int maxHp = 1;
	float speed = 20.0f;
	int reward = 1;
	uint16_t color = Palette::Yellow;
	int pathIndex = 0;
	float pathT = 0.0f;
	float slowTimer = 0.0f;
};

struct ProjectileEntity {
	float x = 0;
	float y = 0;
	float targetX = 0;
	float targetY = 0;
	float speed = 140.0f;
	int damage = 1;
	uint16_t color = Palette::White;
	TowerKind source = TowerKind::Arrow;
	float prevX = 0;
	float prevY = 0;
};

struct ImpactEffectEntity {
	float x = 0;
	float y = 0;
	float radius = 10.0f;
	float timer = 0.0f;
	float duration = CannonSplashFxDuration;
	uint16_t color = Palette::Orange;
};

struct SpawnRuntime {
	int entryIndex = 0;
	int spawnedInEntry = 0;
	float timer = 0.0f;
	bool active = false;
};

struct State {
	Phase phase = Phase::Title;
	int levelIndex = 0;
	int waveIndex = 0;

	int gold = StartingGold;
	int lives = StartingLives;
	int score = 0;

	float cameraX = 0.0f;
	int cursorIndex = 0;      // index into buy positions
	MenuKind menuKind = MenuKind::None;
	int menuSelection = 0;    // build/tower menu selection

	SpawnRuntime spawn{};

	std::vector<TowerEntity> towers;
	std::vector<EnemyEntity> enemies;
	std::vector<ProjectileEntity> projectiles;
	std::vector<ImpactEffectEntity> impactEffects;
};

struct DerivedLevelData {
	std::vector<PointI> pathTiles;
	std::vector<PointI> slotTiles;
	std::vector<BuyPosition> buyPositions;
	PointI startTile{};
	PointI endTile{};
};

struct StepResult {
	State state;
	std::vector<AudioEvent> events;
};

const std::array<LevelDefinition, LevelsCount>& levelDefinitions();
const std::array<TowerStats, static_cast<std::size_t>(TowerKind::Count)>& towerStats();

} // namespace TD

#endif // BIT_FIRMWARE_TDDATA_H
