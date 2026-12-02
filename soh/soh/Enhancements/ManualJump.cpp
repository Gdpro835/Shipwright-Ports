#include <libultraship/bridge.h>
#include "soh/Enhancements/game-interactor/GameInteractor_Hooks.h"
#include "soh/ShipInit.hpp"
#include <soh_assets.h>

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
// auto-jump-at-ledges with an on-demand jump button. With this enhancement, pressing L
// while grounded makes Link perform a real (animated) jump. The Switch 2 (Remake)
// Android touch layout sends this input from its X face button, and on Android a
// physical pad's X face button is bound to L by default as well.

static void OnPlayerUpdateManualJump() {
    if (gPlayState == nullptr) {
        return;
    }

    Player* player = GET_PLAYER(gPlayState);
    Input* input = &gPlayState->state.input[0];

    if (player == nullptr || !CHECK_BTN_ALL(input->press.button, BTN_L)) {
        return;
    }

    // Only jump from the ground; mid-air presses are ignored.
    if (!(player->actor.bgCheckFlags & 1)) {
        return;
    }

    static constexpr u32 blockedStateFlags1 =
        PLAYER_STATE1_INPUT_DISABLED | PLAYER_STATE1_TALKING | PLAYER_STATE1_DEAD | PLAYER_STATE1_HANGING_OFF_LEDGE |
        PLAYER_STATE1_CLIMBING_LEDGE | PLAYER_STATE1_CLIMBING_LADDER | PLAYER_STATE1_FIRST_PERSON |
        PLAYER_STATE1_CHARGING_SPIN_ATTACK | PLAYER_STATE1_ON_HORSE | PLAYER_STATE1_USING_BOOMERANG |
        PLAYER_STATE1_BOOMERANG_THROWN | PLAYER_STATE1_DAMAGED | PLAYER_STATE1_IN_WATER | PLAYER_STATE1_IN_ITEM_CS |
        PLAYER_STATE1_IN_CUTSCENE | PLAYER_STATE1_ITEM_IN_HAND | PLAYER_STATE1_START_CHANGING_HELD_ITEM |
        PLAYER_STATE1_GETTING_ITEM | PLAYER_STATE1_CARRYING_ACTOR | PLAYER_STATE1_SWINGING_BOTTLE;
    if (player->stateFlags1 & blockedStateFlags1) {
        return;
    }

    // Same recipe as the randomizer's Roc's Feather: play the jump animation and launch
    // Link upward. Current momentum is kept, so jumping while moving gives the remake's
    // running jump, while a standing press hops mostly in place.
    func_80838940(player, (LinkAnimationHeader*)&gPlayerAnim_link_rocs_feather_jump, 5.8f, gPlayState, 0);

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

void RegisterManualJump() {
    COND_HOOK(OnPlayerUpdate, CVAR_MANUAL_JUMP_VALUE, OnPlayerUpdateManualJump);
}

static RegisterShipInitFunc initFunc(RegisterManualJump, { CVAR_MANUAL_JUMP_NAME });
