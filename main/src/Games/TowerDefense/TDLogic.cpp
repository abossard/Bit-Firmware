#include "TDLogic.h"

#include <algorithm>
#include <cmath>

namespace TD {
namespace {

constexpr std::array<PointI, 4> Directions = {{
	{ 1, 0 }, { 0, 1 }, { 0, -1 }, { -1, 0 }
}};

bool inBounds(int x, int y){
	return x >= 0 && x < MapWidthTiles && y >= 0 && y < MapHeightTiles;
}

bool isPathTraceTile(char c){
	return c == '#' || c == 'E';
}

bool isPathNeighborTile(char c){
	return c == '#' || c == 'S' || c == 'E';
}

PointF tileCenter(const PointI& t){
	return {
		t.x * TileSize + TileSize * 0.5f,
		t.y * TileSize + TileSize * 0.5f
	};
}

float clampf(float v, float lo, float hi){
	return std::max(lo, std::min(hi, v));
}

float lerpf(float from, float to, float alpha){
	return from + (to - from) * alpha;
}

int findTowerAtSlot(const State& state, int slotIndex){
	for(size_t i = 0; i < state.towers.size(); i++){
		if(state.towers[i].slotIndex == slotIndex){
			return static_cast<int>(i);
		}
	}
	return -1;
}

const TowerStats& statsFor(TowerKind kind){
	return towerStats()[static_cast<size_t>(kind)];
}

float rangeFor(const TowerEntity& tower){
	return statsFor(tower.kind).range[tower.tier];
}

float fireRateFor(const TowerEntity& tower){
	return statsFor(tower.kind).fireRate[tower.tier];
}

int damageFor(const TowerEntity& tower){
	return statsFor(tower.kind).damage[tower.tier];
}

int upgradeCostFor(const TowerEntity& tower){
	if(tower.tier >= 2){
		return 0;
	}
	return statsFor(tower.kind).upgradeCost[tower.tier];
}

DerivedLevelData buildDerived(const LevelDefinition& level){
	DerivedLevelData out;

	// Parse map for start/end/slots.
	for(int y = 0; y < MapHeightTiles; y++){
		const char* row = level.rows[y];
		for(int x = 0; x < MapWidthTiles; x++){
			const char c = row[x];
			if(c == 'S'){
				out.startTile = { x, y };
			}else if(c == 'E'){
				out.endTile = { x, y };
			}else if(c == 's'){
				// Keep only slots adjacent to path/start/end.
				bool adjacent = false;
				for(const auto& d : Directions){
					const int nx = x + d.x;
					const int ny = y + d.y;
					if(!inBounds(nx, ny)){
						continue;
					}
					if(isPathNeighborTile(level.rows[ny][nx])){
						adjacent = true;
						break;
					}
				}
				if(adjacent){
					out.slotTiles.push_back({ x, y });
				}
			}
		}
	}

	// Sort slots by X then Y for stable left/right navigation.
	std::sort(out.slotTiles.begin(), out.slotTiles.end(), [](const PointI& a, const PointI& b){
		if(a.x != b.x) return a.x < b.x;
		return a.y < b.y;
	});

	// Trace path from start to end.
	std::array<std::array<bool, MapWidthTiles>, MapHeightTiles> visited{};
	PointI prev = { -1, -1 };
	PointI cur = out.startTile;
	out.pathTiles.push_back(cur);
	visited[cur.y][cur.x] = true;

	for(int guard = 0; guard < MapWidthTiles * MapHeightTiles; guard++){
		if(cur.x == out.endTile.x && cur.y == out.endTile.y){
			break;
		}

		bool found = false;
		PointI next{};
		for(const auto& d : Directions){
			const int nx = cur.x + d.x;
			const int ny = cur.y + d.y;
			if(!inBounds(nx, ny)) continue;
			if(nx == prev.x && ny == prev.y) continue;
			if(!isPathTraceTile(level.rows[ny][nx])) continue;
			if(visited[ny][nx]) continue;
			next = { nx, ny };
			found = true;
			break;
		}

		if(!found){
			// Allow stepping onto end even if already visited (degenerate loop safety).
			for(const auto& d : Directions){
				const int nx = cur.x + d.x;
				const int ny = cur.y + d.y;
				if(!inBounds(nx, ny)) continue;
				if(nx == prev.x && ny == prev.y) continue;
				if(level.rows[ny][nx] == 'E'){
					next = { nx, ny };
					found = true;
					break;
				}
			}
		}

		if(!found){
			break;
		}

		prev = cur;
		cur = next;
		visited[cur.y][cur.x] = true;
		out.pathTiles.push_back(cur);
	}

	// Buy positions = GO-left + all slots + GO-right.
	out.buyPositions.push_back(BuyPosition{
		.kind = BuyPositionKind::GoLeft,
		.slotIndex = -1,
		.tile = { 0, MapHeightTiles - 1 }
	});

	for(size_t i = 0; i < out.slotTiles.size(); i++){
		out.buyPositions.push_back(BuyPosition{
			.kind = BuyPositionKind::Slot,
			.slotIndex = static_cast<int>(i),
			.tile = out.slotTiles[i]
		});
	}

	out.buyPositions.push_back(BuyPosition{
		.kind = BuyPositionKind::GoRight,
		.slotIndex = -1,
		.tile = { MapWidthTiles - 1, MapHeightTiles - 1 }
	});

	return out;
}

void addEvent(std::vector<AudioEvent>& events, AudioEvent event){
	events.push_back(event);
}

void clampCursor(State& state, const DerivedLevelData& level){
	const int count = static_cast<int>(level.buyPositions.size());
	if(count <= 0){
		state.cursorIndex = 0;
		return;
	}
	state.cursorIndex = std::max(0, std::min(state.cursorIndex, count - 1));
}

PointF buyPositionWorld(const BuyPosition& position){
	return tileCenter(position.tile);
}

int nearestEnemyIndex(const std::vector<EnemyEntity>& enemies, float x, float y, float maxDistance){
	if(enemies.empty()){
		return -1;
	}

	const float maxDistSq = maxDistance * maxDistance;
	int bestIndex = -1;
	float bestDistSq = maxDistSq;

	for(size_t i = 0; i < enemies.size(); i++){
		const float dx = enemies[i].x - x;
		const float dy = enemies[i].y - y;
		const float d2 = dx * dx + dy * dy;
		if(d2 <= bestDistSq){
			bestDistSq = d2;
			bestIndex = static_cast<int>(i);
		}
	}
	return bestIndex;
}

int prioritizedTargetIndex(
		const std::vector<EnemyEntity>& enemies,
		float x,
		float y,
		float maxDistance,
		TargetStrategy strategy
){
	if(enemies.empty()){
		return -1;
	}

	const float maxDistSq = maxDistance * maxDistance;
	int bestIndex = -1;
	float bestDistSq = maxDistSq;
	float bestProgress = -1.0f;
	int bestHp = 0;

	for(size_t i = 0; i < enemies.size(); i++){
		const auto& enemy = enemies[i];
		const float dx = enemy.x - x;
		const float dy = enemy.y - y;
		const float d2 = dx * dx + dy * dy;
		if(d2 > maxDistSq){
			continue;
		}

		const float progress = static_cast<float>(enemy.pathIndex) + enemy.pathT;

		if(bestIndex < 0){
			bestIndex = static_cast<int>(i);
			bestDistSq = d2;
			bestProgress = progress;
			bestHp = enemy.hp;
			continue;
		}

		bool take = false;
		if(strategy == TargetStrategy::First){
			if(progress > bestProgress + 0.0001f){
				take = true;
			}else if(std::abs(progress - bestProgress) <= 0.0001f && d2 < bestDistSq){
				take = true;
			}
		}else if(strategy == TargetStrategy::Strongest){
			if(enemy.hp > bestHp){
				take = true;
			}else if(enemy.hp == bestHp){
				if(progress > bestProgress + 0.0001f){
					take = true;
				}else if(std::abs(progress - bestProgress) <= 0.0001f && d2 < bestDistSq){
					take = true;
				}
			}
		}else{ // Weakest
			if(enemy.hp < bestHp){
				take = true;
			}else if(enemy.hp == bestHp){
				if(progress > bestProgress + 0.0001f){
					take = true;
				}else if(std::abs(progress - bestProgress) <= 0.0001f && d2 < bestDistSq){
					take = true;
				}
			}
		}

		if(take){
			bestIndex = static_cast<int>(i);
			bestDistSq = d2;
			bestProgress = progress;
			bestHp = enemy.hp;
		}
	}

	return bestIndex;
}

void startBattle(State& state, std::vector<AudioEvent>& events){
	state.phase = Phase::Battle;
	state.menuKind = MenuKind::None;
	state.menuSelection = 0;
	state.spawn = SpawnRuntime{
		.entryIndex = 0,
		.spawnedInEntry = 0,
		.timer = 0.0f,
		.active = true
	};
	addEvent(events, AudioEvent::StartWave);
}

} // namespace

State initialState(){
	State s;
	s.phase = Phase::Title;
	s.levelIndex = 0;
	s.waveIndex = 0;
	s.gold = StartingGold;
	s.lives = StartingLives;
	s.score = 0;
	s.cameraX = 0.0f;
	s.cursorIndex = 0;
	s.menuKind = MenuKind::None;
	s.menuSelection = 0;
	s.spawn = SpawnRuntime{};
	s.towers.clear();
	s.enemies.clear();
	s.projectiles.clear();
	s.impactEffects.clear();
	return s;
}

const DerivedLevelData& derivedLevelData(int levelIndex){
	const auto& defs = levelDefinitions();
	static std::array<DerivedLevelData, LevelsCount> cache = {
		buildDerived(defs[0]),
		buildDerived(defs[1]),
		buildDerived(defs[2]),
	};

	const int idx = std::max(0, std::min(levelIndex, LevelsCount - 1));
	return cache[idx];
}

StepResult step(
		const State& current,
		const ButtonsSnapshot& justPressed,
		const ButtonsSnapshot& heldButtons,
		float deltaTimeSec
){
	State next = current;
	std::vector<AudioEvent> events;

	const auto& levels = levelDefinitions();
	const auto& level = levels[next.levelIndex];
	const auto& derived = derivedLevelData(next.levelIndex);

	clampCursor(next, derived);
	next.cameraX = clampf(next.cameraX, 0.0f, static_cast<float>(WorldWidth - ScreenWidth));

	switch(next.phase){
		case Phase::Title: {
			if(justPressed.action){
				next.phase = Phase::Buy;
				addEvent(events, AudioEvent::Accept);
			}
			break;
		}

		case Phase::Buy: {
			if(derived.buyPositions.empty()){
				break;
			}

			clampCursor(next, derived);
			const auto& selectedBuyPos = derived.buyPositions[next.cursorIndex];

			// Auto-center camera on cursor in buy phase.
			const float targetX = clampf(
					buyPositionWorld(selectedBuyPos).x - ScreenWidth * 0.5f,
					0.0f,
					static_cast<float>(WorldWidth - ScreenWidth)
			);
			const float alpha = std::min(1.0f, deltaTimeSec * BuyCameraLerp);
			next.cameraX = lerpf(next.cameraX, targetX, alpha);

			if(next.menuKind == MenuKind::None){
				if(justPressed.left){
					next.cursorIndex = std::max(0, next.cursorIndex - 1);
					addEvent(events, AudioEvent::CursorMove);
				}
				if(justPressed.right){
					next.cursorIndex = std::min(static_cast<int>(derived.buyPositions.size()) - 1, next.cursorIndex + 1);
					addEvent(events, AudioEvent::CursorMove);
				}

				if(justPressed.action){
					const auto& currentBuyPos = derived.buyPositions[next.cursorIndex];
					if(currentBuyPos.kind == BuyPositionKind::GoLeft || currentBuyPos.kind == BuyPositionKind::GoRight){
						if(next.towers.empty()){
							addEvent(events, AudioEvent::Cancel);
						}else{
							startBattle(next, events);
						}
					}else{
						const int towerIndex = findTowerAtSlot(next, currentBuyPos.slotIndex);
						next.menuKind = (towerIndex < 0) ? MenuKind::Build : MenuKind::Tower;
						next.menuSelection = 0;
						addEvent(events, AudioEvent::Accept);
					}
				}

				if(justPressed.cancel){
					addEvent(events, AudioEvent::Cancel);
				}
			}else if(next.menuKind == MenuKind::Build){
				const int towerKinds = static_cast<int>(TowerKind::Count);
				if(justPressed.left){
					next.menuSelection = (next.menuSelection + towerKinds - 1) % towerKinds;
					addEvent(events, AudioEvent::CursorMove);
				}
				if(justPressed.right){
					next.menuSelection = (next.menuSelection + 1) % towerKinds;
					addEvent(events, AudioEvent::CursorMove);
				}

				if(justPressed.action){
					const auto kind = static_cast<TowerKind>(next.menuSelection);
					const auto& stats = statsFor(kind);
					const auto& buyPos = derived.buyPositions[next.cursorIndex];
					if(next.gold >= stats.baseCost && buyPos.kind == BuyPositionKind::Slot){
						next.gold -= stats.baseCost;
						next.towers.push_back(TowerEntity{
							.kind = kind,
							.slotIndex = buyPos.slotIndex,
							.tier = 0,
							.cooldown = 0.0f,
							.investedGold = stats.baseCost,
							.strategy = TargetStrategy::First
						});
						next.menuKind = MenuKind::Tower;
						next.menuSelection = static_cast<int>(TowerMenuAction::Target);
						addEvent(events, AudioEvent::PlaceTower);
					}else{
						addEvent(events, AudioEvent::Cancel);
					}
				}
				if(justPressed.cancel){
					next.menuKind = MenuKind::None;
					next.menuSelection = 0;
					addEvent(events, AudioEvent::Cancel);
				}
			}else if(next.menuKind == MenuKind::Tower){
				if(justPressed.left || justPressed.right){
					const int towerActionCount = 3;
					if(justPressed.left){
						next.menuSelection = (next.menuSelection + towerActionCount - 1) % towerActionCount;
					}else{
						next.menuSelection = (next.menuSelection + 1) % towerActionCount;
					}
					addEvent(events, AudioEvent::CursorMove);
				}

				const auto& buyPos = derived.buyPositions[next.cursorIndex];
				const int towerIndex = (buyPos.kind == BuyPositionKind::Slot)
						? findTowerAtSlot(next, buyPos.slotIndex)
						: -1;

				if(towerIndex < 0){
					next.menuKind = MenuKind::None;
					next.menuSelection = 0;
					break;
				}

				if(justPressed.action){
					auto& tower = next.towers[towerIndex];
					const auto selectedAction = static_cast<TowerMenuAction>(next.menuSelection);
					if(selectedAction == TowerMenuAction::Upgrade){
						if(tower.tier < 2){
							const int cost = upgradeCostFor(tower);
							if(next.gold >= cost){
								next.gold -= cost;
								tower.tier++;
								tower.investedGold += cost;
								addEvent(events, AudioEvent::UpgradeTower);
							}else{
								addEvent(events, AudioEvent::Cancel);
							}
						}else{
							addEvent(events, AudioEvent::Cancel);
						}
					}else if(selectedAction == TowerMenuAction::Target){
						if(tower.strategy == TargetStrategy::First){
							tower.strategy = TargetStrategy::Strongest;
						}else if(tower.strategy == TargetStrategy::Strongest){
							tower.strategy = TargetStrategy::Weakest;
						}else{
							tower.strategy = TargetStrategy::First;
						}
						addEvent(events, AudioEvent::Accept);
					}else{ // Sell
						const int refund = static_cast<int>(std::lround(tower.investedGold * SellRefundRatio));
						next.gold += refund;
						next.towers.erase(next.towers.begin() + towerIndex);
						next.menuKind = MenuKind::None;
						next.menuSelection = 0;
						addEvent(events, AudioEvent::SellTower);
					}
				}

				if(justPressed.cancel){
					next.menuKind = MenuKind::None;
					next.menuSelection = 0;
					addEvent(events, AudioEvent::Cancel);
				}
			}
			break;
		}

		case Phase::Battle: {
			const int scrollDir = (heldButtons.right ? 1 : 0) - (heldButtons.left ? 1 : 0);
			next.cameraX = clampf(
					next.cameraX + scrollDir * BattleScrollSpeed * deltaTimeSec,
					0.0f,
					static_cast<float>(WorldWidth - ScreenWidth)
			);

			for(int i = static_cast<int>(next.impactEffects.size()) - 1; i >= 0; i--){
				auto& fx = next.impactEffects[i];
				fx.timer -= deltaTimeSec;
				if(fx.timer <= 0.0f){
					next.impactEffects.erase(next.impactEffects.begin() + i);
				}
			}

			// Spawn enemies from queue.
			if(next.spawn.active){
				const auto& wave = level.waves[next.waveIndex];
				if(next.spawn.entryIndex < wave.entryCount){
					const auto& entry = wave.entries[next.spawn.entryIndex];
					next.spawn.timer += deltaTimeSec;

					while(next.spawn.spawnedInEntry < entry.count && next.spawn.timer >= entry.delay){
						next.spawn.timer -= entry.delay;
						const auto spawnPos = tileCenter(derived.pathTiles.front());
						next.enemies.push_back(EnemyEntity{
							.x = spawnPos.x,
							.y = spawnPos.y,
							.hp = entry.hp,
							.maxHp = entry.hp,
							.speed = entry.speed,
							.reward = entry.reward,
							.color = entry.color,
							.pathIndex = 0,
							.pathT = 0.0f
						});
						next.spawn.spawnedInEntry++;
					}

					if(next.spawn.spawnedInEntry >= entry.count){
						next.spawn.entryIndex++;
						next.spawn.spawnedInEntry = 0;
						next.spawn.timer = 0.0f;
					}
				}else{
					next.spawn.active = false;
				}
			}

			// Move enemies along path.
			for(int i = static_cast<int>(next.enemies.size()) - 1; i >= 0; i--){
				auto& enemy = next.enemies[i];

				if(enemy.pathIndex >= static_cast<int>(derived.pathTiles.size()) - 1){
					next.enemies.erase(next.enemies.begin() + i);
					next.lives--;
					addEvent(events, AudioEvent::EnemyLeaked);
					continue;
				}

				bool leaked = false;
				enemy.slowTimer = std::max(0.0f, enemy.slowTimer - deltaTimeSec);
				const float speedMul = (enemy.slowTimer > 0.0f) ? MagicSlowMultiplier : 1.0f;
				float remainingMove = enemy.speed * speedMul * deltaTimeSec;

				while(remainingMove > 0.0f && !leaked){
					if(enemy.pathIndex >= static_cast<int>(derived.pathTiles.size()) - 1){
						leaked = true;
						break;
					}

					const auto from = tileCenter(derived.pathTiles[enemy.pathIndex]);
					const auto to = tileCenter(derived.pathTiles[enemy.pathIndex + 1]);
					const float dx = to.x - from.x;
					const float dy = to.y - from.y;
					const float segmentLength = std::sqrt(dx * dx + dy * dy);
					if(segmentLength <= 0.001f){
						enemy.pathIndex++;
						enemy.pathT = 0.0f;
						continue;
					}

					const float segmentRemain = (1.0f - enemy.pathT) * segmentLength;
					if(remainingMove >= segmentRemain){
						remainingMove -= segmentRemain;
						enemy.pathIndex++;
						enemy.pathT = 0.0f;
						if(enemy.pathIndex >= static_cast<int>(derived.pathTiles.size()) - 1){
							leaked = true;
						}
					}else{
						enemy.pathT += remainingMove / segmentLength;
						remainingMove = 0.0f;
					}
				}

				if(leaked){
					next.enemies.erase(next.enemies.begin() + i);
					next.lives--;
					addEvent(events, AudioEvent::EnemyLeaked);
					continue;
				}

				const auto from = tileCenter(derived.pathTiles[enemy.pathIndex]);
				const auto to = tileCenter(derived.pathTiles[enemy.pathIndex + 1]);
				enemy.x = from.x + (to.x - from.x) * enemy.pathT;
				enemy.y = from.y + (to.y - from.y) * enemy.pathT;
			}

			// Towers target and fire.
			for(auto& tower : next.towers){
				tower.cooldown -= deltaTimeSec;
				if(tower.cooldown > 0.0f){
					continue;
				}
				if(tower.slotIndex < 0 || tower.slotIndex >= static_cast<int>(derived.slotTiles.size())){
					continue;
				}

				const auto towerPos = tileCenter(derived.slotTiles[tower.slotIndex]);
				const int targetIndex = prioritizedTargetIndex(
						next.enemies,
						towerPos.x,
						towerPos.y,
						rangeFor(tower),
						tower.strategy
				);
				if(targetIndex < 0){
					continue;
				}

				const auto& target = next.enemies[targetIndex];
				tower.cooldown = 1.0f / std::max(0.05f, fireRateFor(tower));

				next.projectiles.push_back(ProjectileEntity{
					.x = towerPos.x,
					.y = towerPos.y,
					.targetX = target.x,
					.targetY = target.y,
					.speed = (tower.kind == TowerKind::Arrow) ? 180.0f
					         : (tower.kind == TowerKind::Cannon) ? 140.0f : 220.0f,
					.damage = damageFor(tower),
					.color = statsFor(tower.kind).color,
					.source = tower.kind,
					.prevX = towerPos.x,
					.prevY = towerPos.y
				});
			}

			// Move projectiles and apply damage.
			for(int i = static_cast<int>(next.projectiles.size()) - 1; i >= 0; i--){
				auto& proj = next.projectiles[i];
				proj.prevX = proj.x;
				proj.prevY = proj.y;

				const float dx = proj.targetX - proj.x;
				const float dy = proj.targetY - proj.y;
				const float dist = std::sqrt(dx * dx + dy * dy);
				const float move = proj.speed * deltaTimeSec;

				if(dist <= move || dist <= 0.001f){
					int hitIndex = nearestEnemyIndex(next.enemies, proj.targetX, proj.targetY, ProjectileHitRadius);
					if(hitIndex < 0){
						hitIndex = nearestEnemyIndex(next.enemies, proj.targetX, proj.targetY, 9999.0f);
					}
					if(proj.source == TowerKind::Cannon){
						next.impactEffects.push_back(ImpactEffectEntity{
							.x = proj.targetX,
							.y = proj.targetY,
							.radius = CannonSplashRadius,
							.timer = CannonSplashFxDuration,
							.duration = CannonSplashFxDuration,
							.color = Palette::Orange
						});

						std::vector<int> hitIndices;
						const float splashRadiusSq = CannonSplashRadius * CannonSplashRadius;
						for(size_t enemyIdx = 0; enemyIdx < next.enemies.size(); enemyIdx++){
							const float ex = next.enemies[enemyIdx].x - proj.targetX;
							const float ey = next.enemies[enemyIdx].y - proj.targetY;
							if(ex * ex + ey * ey <= splashRadiusSq){
								hitIndices.push_back(static_cast<int>(enemyIdx));
							}
						}
						if(hitIndices.empty() && hitIndex >= 0){
							hitIndices.push_back(hitIndex);
						}

						for(const int enemyIdx : hitIndices){
							next.enemies[enemyIdx].hp -= proj.damage;
						}

						for(int h = static_cast<int>(hitIndices.size()) - 1; h >= 0; h--){
							const int enemyIdx = hitIndices[h];
							if(enemyIdx < 0 || enemyIdx >= static_cast<int>(next.enemies.size())){
								continue;
							}
							if(next.enemies[enemyIdx].hp <= 0){
								next.gold += next.enemies[enemyIdx].reward;
								next.score += next.enemies[enemyIdx].reward;
								next.enemies.erase(next.enemies.begin() + enemyIdx);
								addEvent(events, AudioEvent::EnemyKilled);
							}
						}
					}else if(hitIndex >= 0){
						auto& enemy = next.enemies[hitIndex];
						enemy.hp -= proj.damage;
						if(proj.source == TowerKind::Magic){
							enemy.slowTimer = std::max(enemy.slowTimer, MagicSlowDuration);
						}
						if(enemy.hp <= 0){
							next.gold += enemy.reward;
							next.score += enemy.reward;
							next.enemies.erase(next.enemies.begin() + hitIndex);
							addEvent(events, AudioEvent::EnemyKilled);
						}
					}
					next.projectiles.erase(next.projectiles.begin() + i);
				}else{
					proj.x += (dx / dist) * move;
					proj.y += (dy / dist) * move;
				}
			}

			if(next.lives <= 0){
				next.phase = Phase::GameOver;
				addEvent(events, AudioEvent::GameOver);
				break;
			}

			// Wave clear.
			if(!next.spawn.active && next.enemies.empty()){
				next.projectiles.clear();
				next.impactEffects.clear();
				if(next.waveIndex + 1 < WavesPerLevel){
					next.waveIndex++;
					next.phase = Phase::Buy;
					next.menuKind = MenuKind::None;
					next.menuSelection = 0;
					next.cursorIndex = 0;
					addEvent(events, AudioEvent::WaveCleared);
				}else{
					next.phase = Phase::LevelComplete;
					addEvent(events, AudioEvent::LevelCompleted);
				}
			}
			break;
		}

		case Phase::LevelComplete: {
			if(justPressed.action){
				if(next.levelIndex + 1 < LevelsCount){
					next.levelIndex++;
					next.waveIndex = 0;
					next.phase = Phase::Buy;
					next.cameraX = 0.0f;
					next.cursorIndex = 0;
					next.menuKind = MenuKind::None;
					next.menuSelection = 0;
					next.spawn = SpawnRuntime{};
					next.towers.clear();
					next.enemies.clear();
					next.projectiles.clear();
					next.impactEffects.clear();
					addEvent(events, AudioEvent::Accept);
				}else{
					next.phase = Phase::Victory;
					addEvent(events, AudioEvent::Victory);
				}
			}
			break;
		}

		case Phase::Victory: {
			if(justPressed.action){
				next = initialState();
				addEvent(events, AudioEvent::Accept);
			}
			break;
		}

		case Phase::GameOver: {
			if(justPressed.action){
				next = initialState();
				addEvent(events, AudioEvent::Accept);
			}
			break;
		}
	}

	return StepResult{
		.state = std::move(next),
		.events = std::move(events)
	};
}

} // namespace TD
