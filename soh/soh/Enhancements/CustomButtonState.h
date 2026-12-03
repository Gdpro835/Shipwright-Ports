#pragma once

#include <libultraship/bridge.h>
#include "soh/OTRGlobals.h"

#ifdef __cplusplus
// Aggregated held-state of a custom (rebindable) control deck button. Custom buttons
// use bitmasks above the 16-bit N64 pad, so their state cannot travel through
// OSContPad; instead their mappings are evaluated here, which makes them work with
// gamepad, keyboard and mouse bindings alike, exactly as bound in the input editor.
static inline bool CustomButtonHeld(CONTROLLERBUTTONS_T bitmask) {
    CONTROLLERBUTTONS_T padButtons = 0;
    Ship::Context::GetInstance()->GetControlDeck()->GetControllerByPort(0)->GetButton(bitmask)->UpdatePad(padButtons);
    return (padButtons & bitmask) != 0;
}
#endif
