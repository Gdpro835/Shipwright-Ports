#include <libultraship/bridge.h>
#include "soh/Enhancements/game-interactor/GameInteractor_Hooks.h"
#include "soh/ShipInit.hpp"

#ifdef __ANDROID__
#include <SDL2/SDL.h>
#endif

extern "C" {
#include <z64.h>
#include "functions.h"
#include "variables.h"
#include "macros.h"
extern PlayState* gPlayState;

// z_player.c: stows the currently held sword or item; with nothing held it does nothing.
void Player_UseItem(PlayState* play, Player* player, s32 item);
}

#define CVAR_PUT_AWAY_NAME CVAR_ENHANCEMENT("PutAway")
#define CVAR_PUT_AWAY_DEFAULT 0
#define CVAR_PUT_AWAY_VALUE CVarGetInteger(CVAR_PUT_AWAY_NAME, CVAR_PUT_AWAY_DEFAULT)

// Put away from the Ocarina of Time Switch 2 remake: the B button stows the sword or
// held item. The vanilla A-press path cannot be reused for this because it rolls (or
// toggles Navi) when nothing is held; this enhancement runs the vanilla put-away
// action only when an item is actually in hand, so the button never rolls.
//
// Input routing: in the Switch 2 (Remake) touch layout the B face button is read
// directly from the Android "Touch Overlay" virtual controller (SDL button 3) instead
// of an N64 button, leaving every vanilla binding untouched. The feature is
// Android-only; the checkbox lives in Settings > Touch Controls.

#ifdef __ANDROID__
static SDL_Joystick* FindTouchOverlayJoystick() {
    for (int i = 0; i < SDL_NumJoysticks(); i++) {
        const char* name = SDL_JoystickNameForIndex(i);
        if (name != nullptr && SDL_strstr(name, "Touch Overlay") != nullptr) {
            return SDL_JoystickOpen(i);
        }
    }
    return nullptr;
}

static bool TouchOverlayButtonPressed(int button) {
    static SDL_Joystick* touchOverlay = nullptr;
    if (touchOverlay == nullptr || !SDL_JoystickGetAttached(touchOverlay) ||
        SDL_strstr(SDL_JoystickName(touchOverlay), "Touch Overlay") == nullptr) {
        touchOverlay = FindTouchOverlayJoystick();
    }
    return touchOverlay != nullptr && SDL_JoystickGetButton(touchOverlay, button);
}

static void OnPlayerUpdatePutAway() {
    if (gPlayState == nullptr) {
        return;
    }

    Player* player = GET_PLAYER(gPlayState);
    if (player == nullptr) {
        return;
    }

    // Touch Overlay button 3 = the B face button of the Switch 2 (Remake) layout.
    static bool sPutAwayHeldPrev = false;
    bool putAwayHeld = TouchOverlayButtonPressed(3);
    bool putAwayPressed = putAwayHeld && !sPutAwayHeldPrev;
    sPutAwayHeldPrev = putAwayHeld;
    if (!putAwayPressed) {
        return;
    }

    // Guarded like the vanilla A-press put-away path (Player_ActionHandler_Roll):
    // no Z-targeting, no blocked states, respect the put-away cooldown, and only put
    // away when the sword or an item is actually in hand. Otherwise do nothing.
    static constexpr u32 blockedStateFlags1 =
        PLAYER_STATE1_HOSTILE_LOCK_ON | PLAYER_STATE1_FRIENDLY_ACTOR_FOCUS | PLAYER_STATE1_PARALLEL |
        PLAYER_STATE1_INPUT_DISABLED | PLAYER_STATE1_TALKING | PLAYER_STATE1_DEAD | PLAYER_STATE1_HANGING_OFF_LEDGE |
        PLAYER_STATE1_CLIMBING_LEDGE | PLAYER_STATE1_CLIMBING_LADDER | PLAYER_STATE1_FIRST_PERSON |
        PLAYER_STATE1_ON_HORSE | PLAYER_STATE1_DAMAGED | PLAYER_STATE1_IN_ITEM_CS | PLAYER_STATE1_IN_CUTSCENE |
        PLAYER_STATE1_SWINGING_BOTTLE;
    if (player->stateFlags1 & blockedStateFlags1) {
        return;
    }

    if (gPlayState->msgCtx.ocarinaMode != OCARINA_MODE_00 && gPlayState->msgCtx.ocarinaMode != OCARINA_MODE_04) {
        return;
    }

    if (player->putAwayCooldownTimer != 0) {
        return;
    }

    if (player->heldItemAction < PLAYER_IA_SWORD_MASTER) {
        return;
    }

    Player_UseItem(gPlayState, player, ITEM_NONE);
}
#endif

void RegisterPutAway() {
#ifdef __ANDROID__
    COND_HOOK(OnPlayerUpdate, CVAR_PUT_AWAY_VALUE, OnPlayerUpdatePutAway);
#endif
}

static RegisterShipInitFunc initFunc(RegisterPutAway, { CVAR_PUT_AWAY_NAME });
