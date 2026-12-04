#include "soh/Enhancements/TouchOverlayBridge.h"

#ifdef __ANDROID__
#include <SDL2/SDL.h>
#include <string.h>

#include "soh/Enhancements/CustomButtonState.h"

static SDL_Joystick* FindTouchOverlayJoystick() {
    for (int i = 0; i < SDL_NumJoysticks(); i++) {
        const char* name = SDL_JoystickNameForIndex(i);
        if (name != nullptr && SDL_strstr(name, "Touch Overlay") != nullptr) {
            return SDL_JoystickOpen(i);
        }
    }
    return nullptr;
}

extern "C" bool TouchOverlay_ButtonPressed(int sdlButton) {
    static SDL_Joystick* touchOverlay = nullptr;
    if (touchOverlay == nullptr || !SDL_JoystickGetAttached(touchOverlay) ||
        SDL_strstr(SDL_JoystickName(touchOverlay), "Touch Overlay") == nullptr) {
        touchOverlay = FindTouchOverlayJoystick();
    }
    return touchOverlay != nullptr && SDL_JoystickGetButton(touchOverlay, sdlButton);
}

extern "C" void TouchOverlay_SetButton(int sdlButton, bool pressed) {
    static SDL_Joystick* touchOverlay = nullptr;
    if (touchOverlay == nullptr || !SDL_JoystickGetAttached(touchOverlay) ||
        SDL_strstr(SDL_JoystickName(touchOverlay), "Touch Overlay") == nullptr) {
        touchOverlay = FindTouchOverlayJoystick();
    }
    if (touchOverlay != nullptr) {
        SDL_JoystickSetVirtualButton(touchOverlay, sdlButton, pressed ? 1 : 0);
    }
}

// Deck-backed button state (port 0), rebind-aware: follows whatever bindings the
// button has, regardless of the input source. Used by C code that cannot include the
// C++ helpers, e.g. the remake ocarina note input.
extern "C" bool CustomDeckButtonHeld(uint32_t bitmask) {
    return CustomButtonHeld((CONTROLLERBUTTONS_T)bitmask);
}
#else

extern "C" bool TouchOverlay_ButtonPressed(int sdlButton) {
    return false;
}

extern "C" void TouchOverlay_SetButton(int sdlButton, bool pressed) {
}

extern "C" bool CustomDeckButtonHeld(uint32_t bitmask) {
    return false;
}
#endif
