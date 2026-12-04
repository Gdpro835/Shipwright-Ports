#ifndef TOUCH_OVERLAY_BRIDGE_H
#define TOUCH_OVERLAY_BRIDGE_H

// C-compatible helpers for reading the Android "Touch Overlay" virtual controller
// (SDL virtual gamepad) directly. Enhancements that add remake-style inputs (Manual
// Jump, Put Away, remake ocarina notes) read their face buttons through this bridge,
// so they never collide with vanilla N64 button behaviour.
//
// SDL virtual button indexes match the Touch Overlay SDL mapping:
//   0 = A, 1 = B, 2 = X, 3 = Y, 9 = L1, 10 = R1, 11..14 = D-pad.

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Returns true while the given SDL gamepad button is held on the Touch Overlay
// virtual controller. Always false on non-Android builds or when the overlay
// controller is not attached.
bool TouchOverlay_ButtonPressed(int sdlButton);

// Returns true while the given control deck button (e.g. BTN_CUSTOM_PUT_AWAY) is held
// on port 0, through any of its bindings (gamepad, keyboard or mouse). Always false on
// non-Android builds.
bool CustomDeckButtonHeld(uint32_t bitmask);

// Sets the given raw SDL button on the Touch Overlay virtual controller (used by the
// input editor's press-to-test buttons). No-op on non-Android builds.
void TouchOverlay_SetButton(int sdlButton, bool pressed);

#ifdef __cplusplus
}
#endif

#endif // TOUCH_OVERLAY_BRIDGE_H
