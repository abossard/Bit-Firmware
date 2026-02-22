#ifndef BIT_FIRMWARE_STCORE_H
#define BIT_FIRMWARE_STCORE_H

#include "STData.h"

namespace ST {

// Recomputes buy/sell prices for a specific system.
void determinePrices(State& state, int systemId);

// Applies a single deterministic core action and returns the next state.
StepResult step(const State& current, const Action& action);

} // namespace ST

#endif // BIT_FIRMWARE_STCORE_H
