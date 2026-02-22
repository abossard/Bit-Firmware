#ifndef BIT_FIRMWARE_STDATA_H
#define BIT_FIRMWARE_STDATA_H

#include <array>
#include <cstdint>

namespace ST {

constexpr int MaxTradeItems = 10;
constexpr int MaxSolarSystems = 120;
constexpr int MaxPolitics = 17;
constexpr int MaxWormholes = 6;
constexpr int MaxStatus = 8;
constexpr int MaxTechLevel = 8;
constexpr int MaxResources = 13;
constexpr int MaxSkill = 10;

constexpr int UneventfulStatus = 0;
constexpr int DroughtStatus = 3;
constexpr int BoredomStatus = 4;
constexpr int ColdStatus = 5;
constexpr int CropFailureStatus = 6;
constexpr int LackOfWorkersStatus = 7;

constexpr int NoSpecialResources = 0;
constexpr int MineralRichResource = 1;
constexpr int MineralPoorResource = 2;
constexpr int DesertResource = 3;
constexpr int LotsOfWaterResource = 4;
constexpr int RichSoilResource = 5;
constexpr int PoorSoilResource = 6;
constexpr int RichFaunaResource = 7;
constexpr int LifelessResource = 8;
constexpr int WeirdMushroomsResource = 9;
constexpr int LotsOfHerbsResource = 10;
constexpr int ArtisticResource = 11;
constexpr int WarlikeResource = 12;

constexpr int DUBIOUSSCORE = -5;

constexpr int StarterCredits = 1000;
constexpr int StarterFuelTanks = 14;
constexpr int StarterCostOfFuel = 5;
constexpr int StarterCargoBays = 15;

constexpr int DefaultDifficulty = 2; // NORMAL
constexpr int StartCountDown = 3 + DefaultDifficulty;

constexpr int GalaxyWidth = 150;
constexpr int GalaxyHeight = 110;
constexpr int MinDistance = 6;
constexpr int CloseDistance = 13;

enum class TradeItemId : uint8_t {
	Water = 0,
	Furs = 1,
	Food = 2,
	Ore = 3,
	Games = 4,
	Firearms = 5,
	Medicine = 6,
	Machines = 7,
	Narcotics = 8,
	Robots = 9
};

struct TradeItemDefinition {
	const char* name = "";
	int techProduction = 0;
	int techUsage = 0;
	int techTopProduction = 0;
	int priceLowTech = 0;
	int priceInc = 0;
	int variance = 0;
	int doublePriceStatus = -1;
	int cheapResource = -1;
	int expensiveResource = -1;
	int minTradePrice = 0;
	int maxTradePrice = 0;
	int roundOff = 1;
};

struct PoliticsDefinition {
	const char* name = "";
	int reactionIllegal = 0;
	int strengthPolice = 0;
	int strengthPirates = 0;
	int strengthTraders = 0;
	int minTechLevel = 0;
	int maxTechLevel = MaxTechLevel - 1;
	int bribeLevel = 0;
	bool drugsOk = true;
	bool firearmsOk = true;
	int wanted = -1;
};

struct SolarSystemState {
	int nameIndex = 0;
	int techLevel = 0;
	int politics = 0;
	int status = UneventfulStatus;
	int x = 0;
	int y = 0;
	int specialResources = NoSpecialResources;
	int size = 0;
	std::array<int, MaxTradeItems> qty{};
	int countDown = 0;
	bool visited = false;
};

struct CommanderState {
	int credits = StarterCredits;
	int debt = 0;
	int days = 0;
	int currentSystem = 0;
	int warpSystem = 0;
	int policeRecordScore = 0;
	int traderSkill = 1;
	int fuel = StarterFuelTanks;
	int fuelTanks = StarterFuelTanks;
	int costOfFuel = StarterCostOfFuel;
	int cargoBays = StarterCargoBays;
	std::array<int, MaxTradeItems> cargo{};
};

struct State {
	std::array<SolarSystemState, MaxSolarSystems> solarSystems{};
	std::array<int, MaxWormholes> wormholes{};
	CommanderState commander{};
	std::array<int, MaxTradeItems> buyPrice{};
	std::array<int, MaxTradeItems> sellPrice{};
	std::array<int, MaxTradeItems> buyingPrice{};
	uint32_t rngSeed = 0xC0DEC0DEu;
	int difficulty = DefaultDifficulty;
};

enum class ActionKind : uint8_t {
	None,
	Travel,
	BuyCargo,
	SellCargo,
	BuyFuel
};

struct Action {
	ActionKind kind = ActionKind::None;
	int itemIndex = -1;
	int amount = 0;
	int targetSystem = -1;
};

enum class EventType : uint8_t {
	None,
	InvalidAction,
	InvalidItem,
	InvalidSystem,
	OutOfRange,
	NotEnoughCredits,
	NoCargoSpace,
	NotAvailable,
	NotSellable,
	Traded,
	Traveled,
	Refueled
};

struct Event {
	EventType type = EventType::None;
	int value = 0;
	int aux = 0;
};

struct StepResult {
	State state;
	Event event;
	bool changed = false;
};

const std::array<TradeItemDefinition, MaxTradeItems>& tradeItems();
const std::array<PoliticsDefinition, MaxPolitics>& politics();

State initialState(uint32_t seed = 0xC0DEC0DEu);
void determinePrices(State& state, int systemId);
StepResult step(const State& current, const Action& action);

int cargoUsed(const State& state);
int freeCargo(const State& state);
int realDistance(const SolarSystemState& a, const SolarSystemState& b);
bool canReachSystem(const State& state, int targetSystem);

} // namespace ST

#endif // BIT_FIRMWARE_STDATA_H
