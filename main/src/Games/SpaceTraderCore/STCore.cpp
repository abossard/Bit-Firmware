#include "STCore.h"

#include <algorithm>

namespace ST {
namespace {

constexpr std::array<TradeItemDefinition, MaxTradeItems> TradeItems = {{
		{ "Water", 0, 0, 2, 30, 3, 4, DroughtStatus, LotsOfWaterResource, DesertResource, 30, 50, 1 },
		{ "Furs", 0, 0, 0, 250, 10, 10, ColdStatus, RichFaunaResource, LifelessResource, 230, 280, 5 },
		{ "Food", 1, 0, 1, 100, 5, 5, CropFailureStatus, RichSoilResource, PoorSoilResource, 90, 160, 5 },
		{ "Ore", 2, 2, 3, 350, 20, 10, 1, MineralRichResource, MineralPoorResource, 350, 420, 10 },
		{ "Games", 3, 1, 6, 250, -10, 5, BoredomStatus, ArtisticResource, -1, 160, 270, 5 },
		{ "Firearms", 3, 1, 5, 1250, -75, 100, 1, WarlikeResource, -1, 600, 1100, 25 },
		{ "Medicine", 4, 1, 6, 650, -20, 10, 2, LotsOfHerbsResource, -1, 400, 700, 25 },
		{ "Machines", 4, 3, 5, 900, -30, 5, LackOfWorkersStatus, -1, -1, 600, 800, 25 },
		{ "Narcotics", 5, 0, 5, 3500, -125, 150, BoredomStatus, WeirdMushroomsResource, -1, 2000, 3000, 50 },
		{ "Robots", 6, 4, 7, 5000, -150, 100, LackOfWorkersStatus, -1, -1, 3500, 5000, 100 },
}};

constexpr std::array<PoliticsDefinition, MaxPolitics> Politics = {{
		{ "Anarchy", 0, 0, 7, 1, 0, 5, 7, true, true, static_cast<int>(TradeItemId::Food) },
		{ "Capitalist State", 2, 3, 2, 7, 4, 7, 1, true, true, static_cast<int>(TradeItemId::Ore) },
		{ "Communist State", 6, 6, 4, 4, 1, 5, 5, true, true, -1 },
		{ "Confederacy", 5, 4, 3, 5, 1, 6, 3, true, true, static_cast<int>(TradeItemId::Games) },
		{ "Corporate State", 2, 6, 2, 7, 4, 7, 2, true, true, static_cast<int>(TradeItemId::Robots) },
		{ "Cybernetic State", 0, 7, 7, 5, 6, 7, 0, false, false, static_cast<int>(TradeItemId::Ore) },
		{ "Democracy", 4, 3, 2, 5, 3, 7, 2, true, true, static_cast<int>(TradeItemId::Games) },
		{ "Dictatorship", 3, 4, 5, 3, 0, 7, 2, true, true, -1 },
		{ "Fascist State", 7, 7, 7, 1, 4, 7, 0, false, true, static_cast<int>(TradeItemId::Machines) },
		{ "Feudal State", 1, 1, 6, 2, 0, 3, 6, true, true, static_cast<int>(TradeItemId::Firearms) },
		{ "Military State", 7, 7, 0, 6, 2, 7, 0, false, true, static_cast<int>(TradeItemId::Robots) },
		{ "Monarchy", 3, 4, 3, 4, 0, 5, 4, true, true, static_cast<int>(TradeItemId::Medicine) },
		{ "Pacifist State", 7, 2, 1, 5, 0, 3, 1, true, false, -1 },
		{ "Socialist State", 4, 2, 5, 3, 0, 5, 6, true, true, -1 },
		{ "State of Satori", 0, 1, 1, 1, 0, 1, 0, false, false, -1 },
		{ "Technocracy", 1, 6, 3, 6, 4, 7, 2, true, true, static_cast<int>(TradeItemId::Water) },
		{ "Theocracy", 5, 6, 1, 4, 0, 4, 0, true, true, static_cast<int>(TradeItemId::Narcotics) },
}};

constexpr int MaxPlacementAttempts = 500;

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

int clampInt(int value, int minValue, int maxValue){
	return std::min(maxValue, std::max(minValue, value));
}

int intAbs(int value){
	return value < 0 ? -value : value;
}

int intSqrt(int value){
	if(value <= 0){
		return 0;
	}
	int i = 0;
	while((i * i) < value){
		++i;
	}
	if(i > 0){
		const int upper = i * i;
		const int lower = (i - 1) * (i - 1);
		if((upper - value) > (value - lower)){
			--i;
		}
	}
	return i;
}

int sqrDistance(const SolarSystemState& a, const SolarSystemState& b){
	const int dx = a.x - b.x;
	const int dy = a.y - b.y;
	return dx * dx + dy * dy;
}

bool isIllegalInSystem(int itemIndex, const SolarSystemState& system){
	if(itemIndex < 0 || itemIndex >= MaxTradeItems){
		return true;
	}
	const auto& gov = Politics[system.politics];
	if(itemIndex == static_cast<int>(TradeItemId::Narcotics) && !gov.drugsOk){
		return true;
	}
	if(itemIndex == static_cast<int>(TradeItemId::Firearms) && !gov.firearmsOk){
		return true;
	}
	return false;
}

void initializeTradeItems(State& state, int systemIndex){
	auto& system = state.solarSystems[systemIndex];

	for(int i = 0; i < MaxTradeItems; ++i){
		const auto& item = TradeItems[i];
		if(isIllegalInSystem(i, system) || system.techLevel < item.techProduction){
			system.qty[i] = 0;
			continue;
		}

		int qty = ((9 + randomBounded(state.rngSeed, 5)) -
		           intAbs(item.techTopProduction - system.techLevel)) * (1 + system.size);

		if(i == static_cast<int>(TradeItemId::Robots) || i == static_cast<int>(TradeItemId::Narcotics)){
			qty = ((qty * (5 - state.difficulty)) / (6 - state.difficulty)) + 1;
		}

		if(item.cheapResource >= 0 && system.specialResources == item.cheapResource){
			qty = (qty * 4) / 3;
		}
		if(item.expensiveResource >= 0 && system.specialResources == item.expensiveResource){
			qty = (qty * 3) / 4;
		}
		if(item.doublePriceStatus >= 0 && system.status == item.doublePriceStatus){
			qty /= 5;
		}

		qty = qty - randomBounded(state.rngSeed, 10) + randomBounded(state.rngSeed, 10);
		system.qty[i] = std::max(0, qty);
	}
}

bool wormholeExists(const State& state, int a, int b){
	int index = -1;
	for(int i = 0; i < MaxWormholes; ++i){
		if(state.wormholes[i] == a){
			index = i;
			break;
		}
	}
	if(index < 0){
		return false;
	}
	if(b < 0){
		return true;
	}
	const int nextIndex = (index + 1) % MaxWormholes;
	return state.wormholes[nextIndex] == b;
}

void shuffleStatus(State& state){
	for(auto& system : state.solarSystems){
		if(system.status > UneventfulStatus){
			if(randomBounded(state.rngSeed, 100) < 15){
				system.status = UneventfulStatus;
			}
			continue;
		}

		if(randomBounded(state.rngSeed, 100) < 15){
			system.status = 1 + randomBounded(state.rngSeed, MaxStatus - 1);
		}
	}
}

void changeQuantities(State& state){
	for(int i = 0; i < MaxSolarSystems; ++i){
		auto& system = state.solarSystems[i];
		if(system.countDown <= 0){
			continue;
		}

		--system.countDown;
		if(system.countDown > StartCountDown){
			system.countDown = StartCountDown;
			continue;
		}

		if(system.countDown <= 0){
			initializeTradeItems(state, i);
			continue;
		}

		for(int j = 0; j < MaxTradeItems; ++j){
			if(isIllegalInSystem(j, system) || system.techLevel < TradeItems[j].techProduction){
				system.qty[j] = 0;
				continue;
			}
			int qty = system.qty[j] + randomBounded(state.rngSeed, 5) - randomBounded(state.rngSeed, 5);
			system.qty[j] = std::max(0, qty);
		}
	}
}

long standardPrice(const State& state, int good, const SolarSystemState& system){
	if(good < 0 || good >= MaxTradeItems){
		return 0;
	}

	const auto& item = TradeItems[good];
	const auto& gov = Politics[system.politics];

	if((good == static_cast<int>(TradeItemId::Narcotics) && !gov.drugsOk) ||
	   (good == static_cast<int>(TradeItemId::Firearms) && !gov.firearmsOk)){
		return 0;
	}

	long price = item.priceLowTech + (system.techLevel * item.priceInc);
	if(gov.wanted == good){
		price = (price * 4) / 3;
	}

	price = (price * (100 - (2 * gov.strengthTraders))) / 100;
	price = (price * (100 - system.size)) / 100;

	if(system.specialResources > 0){
		if(item.cheapResource >= 0 && system.specialResources == item.cheapResource){
			price = (price * 3) / 4;
		}
		if(item.expensiveResource >= 0 && system.specialResources == item.expensiveResource){
			price = (price * 4) / 3;
		}
	}

	if(system.techLevel < item.techUsage || price < 0){
		return 0;
	}

	(void)state;
	return price;
}

void recalculateBuyPrices(State& state, int systemId){
	const auto& system = state.solarSystems[systemId];
	const int traderSkill = clampInt(state.commander.traderSkill, 0, MaxSkill);

	for(int i = 0; i < MaxTradeItems; ++i){
		const auto& item = TradeItems[i];
		if(system.techLevel < item.techProduction || isIllegalInSystem(i, system)){
			state.buyPrice[i] = 0;
			continue;
		}

		int buy = state.sellPrice[i];
		if(state.commander.policeRecordScore < DUBIOUSSCORE){
			buy = (buy * 100) / 90;
		}

		buy = (buy * (103 + (MaxSkill - traderSkill))) / 100;
		if(buy <= state.sellPrice[i]){
			buy = state.sellPrice[i] + 1;
		}

		state.buyPrice[i] = buy;
	}
}

void placeSystem(State& state, int index, int x, int y, int techLevel, int politicsIndex){
	auto& system = state.solarSystems[index];
	system.nameIndex = index;
	system.x = x;
	system.y = y;
	system.techLevel = techLevel;
	system.politics = politicsIndex;
	system.specialResources = (randomBounded(state.rngSeed, 5) >= 3) ? 1 + randomBounded(state.rngSeed, MaxResources - 1) : NoSpecialResources;
	system.size = randomBounded(state.rngSeed, 5);
	system.status = (randomBounded(state.rngSeed, 100) < 15) ? (1 + randomBounded(state.rngSeed, MaxStatus - 1)) : UneventfulStatus;
	system.countDown = 0;
	system.visited = false;
	initializeTradeItems(state, index);
}

bool pickTechAndPolitics(State& state, int& techLevel, int& politicsIndex){
	for(int attempts = 0; attempts < MaxPlacementAttempts; ++attempts){
		techLevel = randomBounded(state.rngSeed, MaxTechLevel);
		politicsIndex = randomBounded(state.rngSeed, MaxPolitics);
		const auto& gov = Politics[politicsIndex];
		if(gov.minTechLevel <= techLevel && techLevel <= gov.maxTechLevel){
			return true;
		}
	}
	return false;
}

void generateGalaxy(State& state){
	for(int i = 0; i < MaxWormholes; ++i){
		state.wormholes[i] = i;
	}

	for(int i = 0; i < MaxSolarSystems; ++i){
		bool placed = false;
		for(int attempts = 0; attempts < MaxPlacementAttempts && !placed; ++attempts){
			int x = 0;
			int y = 0;
			if(i < MaxWormholes){
				x = ((CloseDistance / 2) - randomBounded(state.rngSeed, CloseDistance)) +
				    ((GalaxyWidth * (1 + 2 * (i % 3))) / 6);
				y = ((CloseDistance / 2) - randomBounded(state.rngSeed, CloseDistance)) +
				    ((GalaxyHeight * (i < 3 ? 1 : 3)) / 4);
			}else{
				x = 1 + randomBounded(state.rngSeed, GalaxyWidth - 2);
				y = 1 + randomBounded(state.rngSeed, GalaxyHeight - 2);
			}
			x = clampInt(x, 1, GalaxyWidth - 2);
			y = clampInt(y, 1, GalaxyHeight - 2);

			bool tooClose = false;
			bool closeFound = (i < MaxWormholes);
			if(i >= MaxWormholes){
				for(int j = 0; j < i; ++j){
					const int dx = state.solarSystems[j].x - x;
					const int dy = state.solarSystems[j].y - y;
					const int distance = (dx * dx) + (dy * dy);
					if(distance <= (MinDistance + 1) * (MinDistance + 1)){
						tooClose = true;
						break;
					}
					if(distance < CloseDistance * CloseDistance){
						closeFound = true;
					}
				}
			}
			if(tooClose || !closeFound){
				continue;
			}

			int techLevel = 0;
			int politicsIndex = 0;
			if(!pickTechAndPolitics(state, techLevel, politicsIndex)){
				continue;
			}

			placeSystem(state, i, x, y, techLevel, politicsIndex);
			placed = true;
		}

		if(!placed){
			int techLevel = randomBounded(state.rngSeed, MaxTechLevel);
			int politicsIndex = randomBounded(state.rngSeed, MaxPolitics);
			placeSystem(
					state,
					i,
					1 + randomBounded(state.rngSeed, GalaxyWidth - 2),
					1 + randomBounded(state.rngSeed, GalaxyHeight - 2),
					techLevel,
					politicsIndex
			);
		}
	}

	for(int i = 0; i < MaxWormholes; ++i){
		const int j = randomBounded(state.rngSeed, MaxWormholes);
		std::swap(state.wormholes[i], state.wormholes[j]);
	}
}

int chooseStarterSystem(State& state){
	int selected = 0;
	for(int i = 0; i < 200; ++i){
		const int candidate = randomBounded(state.rngSeed, MaxSolarSystems);
		const auto& system = state.solarSystems[candidate];
		if(i < 100 && (system.techLevel <= 0 || system.techLevel >= 6)){
			continue;
		}

		int reachable = 0;
		for(int j = 0; j < MaxSolarSystems; ++j){
			if(j == candidate){
				continue;
			}
			if(sqrDistance(system, state.solarSystems[j]) <= (StarterFuelTanks * StarterFuelTanks)){
				++reachable;
				if(reachable >= 3){
					return candidate;
				}
			}
		}
		selected = candidate;
	}
	return selected;
}

Event invalidItemEvent(){
	return Event{ EventType::InvalidItem, 0, 0 };
}

Event invalidSystemEvent(){
	return Event{ EventType::InvalidSystem, 0, 0 };
}

} // namespace

const std::array<TradeItemDefinition, MaxTradeItems>& tradeItems(){
	return TradeItems;
}

const std::array<PoliticsDefinition, MaxPolitics>& politics(){
	return Politics;
}

State initialState(uint32_t seed){
	State state{};
	state.rngSeed = seed;
	state.difficulty = DefaultDifficulty;

	generateGalaxy(state);

	state.commander.credits = StarterCredits;
	state.commander.debt = 0;
	state.commander.days = 0;
	state.commander.policeRecordScore = 0;
	state.commander.traderSkill = 1;
	state.commander.fuelTanks = StarterFuelTanks;
	state.commander.fuel = StarterFuelTanks;
	state.commander.costOfFuel = StarterCostOfFuel;
	state.commander.cargoBays = StarterCargoBays;

	const int startSystem = chooseStarterSystem(state);
	state.commander.currentSystem = startSystem;
	state.commander.warpSystem = startSystem;
	state.solarSystems[startSystem].visited = true;

	for(int i = 0; i < MaxTradeItems; ++i){
		state.commander.cargo[i] = 0;
		state.buyingPrice[i] = 0;
	}

	determinePrices(state, startSystem);
	return state;
}

int cargoUsed(const State& state){
	int total = 0;
	for(int qty : state.commander.cargo){
		total += qty;
	}
	return total;
}

int freeCargo(const State& state){
	return std::max(0, state.commander.cargoBays - cargoUsed(state));
}

int realDistance(const SolarSystemState& a, const SolarSystemState& b){
	return intSqrt(sqrDistance(a, b));
}

bool canReachSystem(const State& state, int targetSystem){
	if(targetSystem < 0 || targetSystem >= MaxSolarSystems){
		return false;
	}
	const int current = state.commander.currentSystem;
	if(targetSystem == current){
		return false;
	}
	if(wormholeExists(state, current, targetSystem)){
		return true;
	}
	const int distance = realDistance(state.solarSystems[current], state.solarSystems[targetSystem]);
	return distance > 0 && distance <= state.commander.fuel;
}

void determinePrices(State& state, int systemId){
	const auto& system = state.solarSystems[systemId];
	for(int i = 0; i < MaxTradeItems; ++i){
		long buyPrice = standardPrice(state, i, system);
		if(buyPrice <= 0){
			state.buyPrice[i] = 0;
			state.sellPrice[i] = 0;
			continue;
		}

		if(TradeItems[i].doublePriceStatus >= 0 && system.status == TradeItems[i].doublePriceStatus){
			buyPrice = (buyPrice * 3) / 2;
		}

		buyPrice = buyPrice + randomBounded(state.rngSeed, TradeItems[i].variance) -
		           randomBounded(state.rngSeed, TradeItems[i].variance);
		if(buyPrice <= 0){
			state.buyPrice[i] = 0;
			state.sellPrice[i] = 0;
			continue;
		}

		int sellPrice = static_cast<int>(buyPrice);
		if(state.commander.policeRecordScore < DUBIOUSSCORE){
			sellPrice = (sellPrice * 90) / 100;
		}

		state.buyPrice[i] = static_cast<int>(buyPrice);
		state.sellPrice[i] = sellPrice;
	}

	recalculateBuyPrices(state, systemId);
}

StepResult step(const State& current, const Action& action){
	StepResult result{ current, Event{}, false };

	switch(action.kind){
		case ActionKind::None:
			return result;

		case ActionKind::Travel:
		{
			if(action.targetSystem < 0 || action.targetSystem >= MaxSolarSystems){
				result.event = invalidSystemEvent();
				return result;
			}
			if(!canReachSystem(current, action.targetSystem)){
				result.event = Event{ EventType::OutOfRange, 0, 0 };
				return result;
			}

			const int currentSystem = result.state.commander.currentSystem;
			const bool viaWormhole = wormholeExists(result.state, currentSystem, action.targetSystem);
			const int wormholeTax = viaWormhole ? (result.state.commander.costOfFuel * 25) : 0;
			if(wormholeTax > result.state.commander.credits){
				result.event = Event{ EventType::NotEnoughCredits, wormholeTax, 0 };
				return result;
			}

			result.state.commander.credits -= wormholeTax;
			result.state.solarSystems[currentSystem].countDown = StartCountDown;

			int distance = 0;
			if(!viaWormhole){
				distance = realDistance(
						result.state.solarSystems[currentSystem],
						result.state.solarSystems[action.targetSystem]
				);
				result.state.commander.fuel = std::max(0, result.state.commander.fuel - distance);
			}

			++result.state.commander.days;
			result.state.commander.currentSystem = action.targetSystem;
			result.state.commander.warpSystem = action.targetSystem;
			result.state.solarSystems[action.targetSystem].visited = true;

			if(result.state.commander.days % 3 == 0 && result.state.commander.policeRecordScore > 0){
				--result.state.commander.policeRecordScore;
			}
			if(result.state.commander.policeRecordScore < DUBIOUSSCORE){
				if(result.state.difficulty <= 2 ||
				   (result.state.difficulty > 0 && result.state.commander.days % result.state.difficulty == 0)){
					++result.state.commander.policeRecordScore;
				}
			}

			shuffleStatus(result.state);
			changeQuantities(result.state);
			determinePrices(result.state, action.targetSystem);

			result.event = Event{ EventType::Traveled, distance, action.targetSystem };
			result.changed = true;
			return result;
		}

		case ActionKind::BuyCargo:
		{
			if(action.itemIndex < 0 || action.itemIndex >= MaxTradeItems){
				result.event = invalidItemEvent();
				return result;
			}
			if(action.amount <= 0){
				result.event = Event{ EventType::InvalidAction, 0, 0 };
				return result;
			}

			const int currentSystem = result.state.commander.currentSystem;
			auto& system = result.state.solarSystems[currentSystem];
			const int item = action.itemIndex;
			if(system.qty[item] <= 0 || result.state.buyPrice[item] <= 0){
				result.event = Event{ EventType::NotAvailable, 0, 0 };
				return result;
			}

			if(freeCargo(result.state) <= 0){
				result.event = Event{ EventType::NoCargoSpace, 0, 0 };
				return result;
			}

			const int affordable = result.state.commander.credits / result.state.buyPrice[item];
			if(affordable <= 0){
				result.event = Event{ EventType::NotEnoughCredits, result.state.buyPrice[item], 0 };
				return result;
			}

			int toBuy = std::min(action.amount, system.qty[item]);
			toBuy = std::min(toBuy, freeCargo(result.state));
			toBuy = std::min(toBuy, affordable);
			if(toBuy <= 0){
				result.event = Event{ EventType::InvalidAction, 0, 0 };
				return result;
			}

			result.state.commander.cargo[item] += toBuy;
			result.state.commander.credits -= toBuy * result.state.buyPrice[item];
			result.state.buyingPrice[item] += toBuy * result.state.buyPrice[item];
			system.qty[item] -= toBuy;

			result.event = Event{ EventType::Traded, toBuy, result.state.buyPrice[item] };
			result.changed = true;
			return result;
		}

		case ActionKind::SellCargo:
		{
			if(action.itemIndex < 0 || action.itemIndex >= MaxTradeItems){
				result.event = invalidItemEvent();
				return result;
			}
			if(action.amount <= 0){
				result.event = Event{ EventType::InvalidAction, 0, 0 };
				return result;
			}

			const int item = action.itemIndex;
			const int currentCargo = result.state.commander.cargo[item];
			if(currentCargo <= 0){
				result.event = Event{ EventType::NotAvailable, 0, 0 };
				return result;
			}
			if(result.state.sellPrice[item] <= 0){
				result.event = Event{ EventType::NotSellable, 0, 0 };
				return result;
			}

			const int toSell = std::min(action.amount, currentCargo);
			const int remaining = currentCargo - toSell;
			result.state.buyingPrice[item] = (result.state.buyingPrice[item] * remaining) / currentCargo;
			result.state.commander.cargo[item] = remaining;
			result.state.commander.credits += toSell * result.state.sellPrice[item];

			result.event = Event{ EventType::Traded, -toSell, result.state.sellPrice[item] };
			result.changed = true;
			return result;
		}

		case ActionKind::BuyFuel:
		{
			if(action.amount <= 0){
				result.event = Event{ EventType::InvalidAction, 0, 0 };
				return result;
			}

			const int missingFuel = std::max(0, result.state.commander.fuelTanks - result.state.commander.fuel);
			const int maxFuelCost = missingFuel * result.state.commander.costOfFuel;
			int spend = std::min(action.amount, maxFuelCost);
			spend = std::min(spend, result.state.commander.credits);
			const int parsecs = spend / result.state.commander.costOfFuel;
			if(parsecs <= 0){
				result.event = Event{ EventType::NotEnoughCredits, result.state.commander.costOfFuel, 0 };
				return result;
			}

			result.state.commander.fuel += parsecs;
			result.state.commander.credits -= parsecs * result.state.commander.costOfFuel;
			result.event = Event{ EventType::Refueled, parsecs, 0 };
			result.changed = true;
			return result;
		}
	}

	result.event = Event{ EventType::InvalidAction, 0, 0 };
	return result;
}

} // namespace ST
