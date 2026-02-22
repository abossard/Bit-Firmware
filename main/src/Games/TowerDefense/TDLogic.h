#ifndef BIT_FIRMWARE_TDLOGIC_H
#define BIT_FIRMWARE_TDLOGIC_H

#include "TDData.h"

namespace TD {

State initialState();

const DerivedLevelData& derivedLevelData(int levelIndex);

StepResult step(
		const State& current,
		const ButtonsSnapshot& justPressed,
		const ButtonsSnapshot& heldButtons,
		float deltaTimeSec
);

} // namespace TD

#endif // BIT_FIRMWARE_TDLOGIC_H
