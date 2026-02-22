#ifndef BIT_FIRMWARE_C4LOGIC_H
#define BIT_FIRMWARE_C4LOGIC_H

#include "C4Data.h"

namespace C4 {

State initialState();

StepResult step(
		const State& current,
		const ButtonsSnapshot& justPressed,
		const ButtonsSnapshot& heldButtons,
		float deltaTimeSec
);

} // namespace C4

#endif // BIT_FIRMWARE_C4LOGIC_H
