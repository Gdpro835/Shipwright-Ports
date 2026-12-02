#include <libultraship/bridge.h>
#include "soh/Enhancements/game-interactor/GameInteractor_Hooks.h"
#include "soh/ShipInit.hpp"
#include <soh_assets.h>

#ifdef __ANDROID__
#include <SDL2/SDL.h>
#endif

extern "C" {
#include <z64.h>
#include "functions.h"
#include "variables.h"
#include "macros.h"
#include "objects/gameplay_keep/gameplay_keep.h"
extern PlayState* gPlayState;
}

#define CVAR_MANUAL_JUMP_NAME CVAR_ENHANCEMENT("ManualJump")
#define CVAR_MANUAL_JUMP_DEFAULT 0
#define CVAR_MANUAL_JUMP_VALUE CVarGetInteger(CVAR_MANUAL_JUMP_NAME, CVAR_MANUAL_JUMP_DEFAULT)

// Manual jump from the Ocarina of Time Switch 2 remake: the remake replaces the N64's
// auto-jump-at-ledges with an on-demand jump button.
//
// Input routing: in the Switch 2 (Remake) touch layout the X face button is read
// directly from the Android "Touch Overlay" virtual controller (SDL button 2) instead
// of an N64 button, so jumping never collides with vanilla button behaviour (L minimap
// toggling, ocarina song disabling, ...). The screen L button keeps its vanilla role.
// On desktop builds the input is the L button press instead; the press bit is cleared
// after jumping so the minimap toggle (which runs later, in the draw phase) does not
// fire on the same frame.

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
#endif

static bool CanManualJump(Player* player, PlayState* play) {
    // Only jump from the ground; mid-air presses are ignored.
    if (!(player->actor.bgCheckFlags & 1)) {
        return false;
    }

    // Don't jump while the ocarina is out (L disables songs there).
    if (play->msgCtx.ocarinaMode != OCARINA_MODE_00 && play->msgCtx.ocarinaMode != OCARINA_MODE_04) {
        return false;
    }

    static constexpr u32 blockedStateFlags1 =
        PLAYER_STATE1_INPUT_DISABLED | PLAYER_STATE1_TALKING | PLAYER_STATE1_DEAD | PLAYER_STATE1_HANGING_OFF_LEDGE |
        PLAYER_STATE1_CLIMBING_LEDGE | PLAYER_STATE1_CLIMBING_LADDER | PLAYER_STATE1_FIRST_PERSON |
        PLAYER_STATE1_CHARGING_SPIN_ATTACK | PLAYER_STATE1_ON_HORSE | PLAYER_STATE1_USING_BOOMERANG |
        PLAYER_STATE1_BOOMERANG_THROWN | PLAYER_STATE1_DAMAGED | PLAYER_STATE1_IN_WATER | PLAYER_STATE1_IN_ITEM_CS |
        PLAYER_STATE1_IN_CUTSCENE | PLAYER_STATE1_ITEM_IN_HAND | PLAYER_STATE1_START_CHANGING_HELD_ITEM |
        PLAYER_STATE1_GETTING_ITEM | PLAYER_STATE1_CARRYING_ACTOR | PLAYER_STATE1_SWINGING_BOTTLE;
    return !(player->stateFlags1 & blockedStateFlags1);
}

static void DoManualJump(PlayState* play, Player* player) {
    // Same recipe as the randomizer's Roc's Feather: play the jump animation and launch
    // Link upward. Current momentum is kept, so jumping while moving gives the remake's
    // running jump, while a standing press hops mostly in place.
    func_80838940(player, (LinkAnimationHeader*)&gPlayerAnim_link_rocs_feather_jump, 5.8f, play, 0);

    // Actionvar needed to prevent weird animation morph.
    player->av2.actionVar2 = 1;

    f32 forwardSpeed = player->linearVelocity;
    if (forwardSpeed < 2.0f) {
        forwardSpeed = 2.0f;
    }
    player->linearVelocity = forwardSpeed;
    player->actor.world.rot.y = player->yaw = player->actor.shape.rot.y;
    player->actor.velocity.y = (gSaveContext.linkAge == LINK_AGE_CHILD) ? 7.0f : 7.5f;

    // Remove hopping state left by sidehops/backflips so ledges can still be grabbed.
    player->stateFlags2 &= ~(PLAYER_STATE2_HOPPING);

    Player_PlaySfx(&player->actor, NA_SE_PL_SKIP);
}

static void OnPlayerUpdateManualJump() {
    if (gPlayState == nullptr) {
        return;
    }

    Player* player = GET_PLAYER(gPlayState);
    if (player == nullptr) {
        return;
    }

#ifdef __ANDROID__
    // Touch Overlay button 2 = the X face button of the Switch 2 (Remake) layout.
    static bool sJumpHeldPrev = false;
    bool jumpHeld = TouchOverlayButtonPressed(2);
    bool jumpPressed = jumpHeld && !sJumpHeldPrev;
    sJumpHeldPrev = jumpHeld;
    if (!jumpPressed) {
        return;
    }
#else
    Input* input = &gPlayState->state.input[0];
    if (!CHECK_BTN_ALL(input->press.button, BTN_L)) {
        return;
    }
#endif

    if (!CanManualJump(player, gPlayState)) {
        return;
    }

    DoManualJump(gPlayState, player);

#ifndef __ANDROID__
    // Suppress the other vanilla BTN_L consumers this frame: the minimap toggle
    // (z_map_exp.c) runs later, in the draw phase.
    input->press.button &= ~BTN_L;
#endif
}

void RegisterManualJump() {
    COND_HOOK(OnPlayerUpdate, CVAR_MANUAL_JUMP_VALUE, OnPlayerUpdateManualJump);
}

static RegisterShipInitFunc initFunc(RegisterManualJump, { CVAR_MANUAL_JUMP_NAME });
