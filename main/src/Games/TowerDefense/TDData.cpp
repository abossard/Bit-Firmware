#include "TDData.h"

namespace TD {

static WaveDefinition makeWave(std::initializer_list<SpawnEntry> entries){
	WaveDefinition w;
	w.entryCount = static_cast<int>(entries.size());
	int i = 0;
	for(const auto& e : entries){
		if(i >= MaxWaveEntries) break;
		w.entries[i++] = e;
	}
	return w;
}

const std::array<TowerStats, static_cast<std::size_t>(TowerKind::Count)>& towerStats(){
	static const std::array<TowerStats, static_cast<std::size_t>(TowerKind::Count)> stats = {
		TowerStats{
			.baseCost = 10,
			.damage = { 2, 3, 4 },
			.range = { 46.0f, 54.0f, 60.0f },
			.fireRate = { 1.4f, 1.7f, 2.0f },
			.upgradeCost = { 10, 14 },
			.color = Palette::Green
		},
		TowerStats{
			.baseCost = 16,
			.damage = { 6, 10, 15 },
			.range = { 26.0f, 29.0f, 32.0f },
			.fireRate = { 0.55f, 0.70f, 0.85f },
			.upgradeCost = { 14, 22 },
			.color = Palette::Orange
		},
		TowerStats{
			.baseCost = 24,
			.damage = { 2, 3, 5 },
			.range = { 50.0f, 56.0f, 62.0f },
			.fireRate = { 1.8f, 2.1f, 2.4f },
			.upgradeCost = { 18, 26 },
			.color = Palette::Blue
		},
	};
	return stats;
}

const std::array<LevelDefinition, LevelsCount>& levelDefinitions(){
	static const std::array<const char*, MapHeightTiles> level1Map = {
		"....s.s..s...s......",
		"......########......",
		"...s..#..s...#..s...",
		"S######..s...#......",
		"..s..ss.....s#..s...",
		".............######E",
		"......s.....ss......",
		"....................",
	};

	static const std::array<const char*, MapHeightTiles> level2Map = {
		"....s..........s....",
		"....############....",
		"....#..s..s..s.#....",
		"....#..........#....",
		"..s.#.s..s..s..#.s..",
		"S####s.........#....",
		".....s....s...s####E",
		"....................",
	};

	static const std::array<const char*, MapHeightTiles> level3Map = {
		"..s...s.s.s.........",
		"S########...s.......",
		"........#...#######E",
		"...s..s.#.s.#.s.....",
		"........#...#...s...",
		"........#...#.......",
		"....s.s.#####.s.....",
		"........s...s.......",
	};

	static const std::array<LevelDefinition, LevelsCount> defs = {
		LevelDefinition{
			.rows = level1Map,
			.waves = {
				makeWave({ { 6,  8, 24.0f,  2, Palette::Green,  0.90f } }),
				makeWave({ { 8, 10, 26.0f,  2, Palette::Green,  0.75f } }),
				makeWave({ { 6, 12, 21.0f,  3, Palette::Yellow, 0.72f },
				           { 3, 24, 14.0f,  5, Palette::Orange, 1.00f } }),
				makeWave({ {10, 14, 22.0f,  3, Palette::Green,  0.62f },
				           { 2, 40, 10.0f,  8, Palette::Orange, 1.20f } }),
				makeWave({ {12, 16, 24.0f,  4, Palette::Yellow, 0.56f },
				           { 2, 70,  9.0f, 12, Palette::Red,    1.40f } }),
			}
		},
		LevelDefinition{
			.rows = level2Map,
			.waves = {
				makeWave({ { 8, 20, 26.0f,  4, Palette::Yellow, 0.62f },
				           { 4, 32, 14.0f,  8, Palette::Orange, 1.05f } }),
				makeWave({ {10, 22, 28.0f,  4, Palette::Green,  0.55f },
				           { 3, 45, 12.0f, 10, Palette::Orange, 1.10f } }),
				makeWave({ { 8, 28, 23.0f,  5, Palette::Yellow, 0.56f },
				           { 4, 56, 11.0f, 12, Palette::Red,    1.05f } }),
				makeWave({ {10, 30, 24.0f,  6, Palette::Green,  0.50f },
				           { 4, 64, 11.0f, 13, Palette::Red,    0.95f } }),
				makeWave({ {12, 36, 26.0f,  7, Palette::Yellow, 0.44f },
				           { 3, 95,  9.5f, 18, Palette::Pink,   1.10f } }),
			}
		},
		LevelDefinition{
			.rows = level3Map,
			.waves = {
				makeWave({ {10, 42, 27.0f,  8, Palette::Yellow, 0.45f },
				           { 4, 90, 10.0f, 16, Palette::Red,    1.00f } }),
				makeWave({ {12, 46, 28.0f,  8, Palette::Green,  0.42f },
				           { 5,110,  9.5f, 20, Palette::Pink,   0.95f } }),
				makeWave({ {12, 54, 27.0f,  9, Palette::Yellow, 0.40f },
				           { 6,130,  8.8f, 22, Palette::Pink,   0.90f } }),
				makeWave({ {14, 58, 29.0f, 10, Palette::Green,  0.36f },
				           { 4,190,  7.8f, 30, Palette::Peach,  1.00f } }),
				makeWave({ {12, 70, 30.0f, 12, Palette::Yellow, 0.35f },
				           { 5,260,  7.0f, 45, Palette::Peach,  1.05f } }),
			}
		},
	};

	return defs;
}

} // namespace TD
