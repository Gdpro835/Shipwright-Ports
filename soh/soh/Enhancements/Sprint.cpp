#include <libultraship/bridge.h>
#include "soh/Enhancements/game-interactor/GameInteractor_Hooks.h"
#include "soh/ShipInit.hpp"

#include <math.h>

extern "C" {
#include <z64.h>
#include "functions.h"
#include "variables.h"
#include "macros.h"
extern PlayState* gPlayState;
}

#define CVAR_SPRINT_NAME CVAR_ENHANCEMENT("Sprint")
#define CVAR_SPRINT_DEFAULT 0
#define CVAR_SPRINT_VALUE CVarGetInteger(CVAR_SPRINT_NAME, CVAR_SPRINT_DEFAULT)

// Dash (sprint) from the Ocarina of Time Switch 2 remake: holding the action button (A)
// while moving on the ground keeps Link at dash speed, faster than the vanilla run.
// Tapping A while moving still performs the vanilla roll, and holding A after a roll
// chains into the dash, matching the remake. Z-targeting is excluded so the lock-on A
// actions (jump attack, side hop, backflip) keep working. The Switch 2 (Remake) Android
// touch layout sends this input from its A face button (hold), and physical pads map the
// A face button to the action button by default.

#define SPRINT_SPEED 8.5f // faster than the vanilla run, close to roll speed
#define SPRINT_STICK_THRESHOLD 20.0f

static void OnPlayerUpdateSprint() {
    if (gPlayState == nullptr) {
        return;
    }

    Player* player = GET_PLAYER(gPlayState);
    Input* input = &gPlayState->state.input[0];

    if (player == nullptr || !CHECK_BTN_ALL(input->cur.button, BTN_A)) {
        return;
    }

    // Only dash while grounded and actually pushing the control stick.
    if (!(player->actor.bgCheckFlags & 1)) {
        return;
    }

    f32 stickX = input->cur.stick_x;
    f32 stickY = input->cur.stick_y;
    if (sqrtf(stickX * stickX + stickY * stickY) < SPRINT_STICK_THRESHOLD) {
        return;
    }

    // Keep the lock-on A actions (jump attack, side hop, backflip) and blocked states intact.
    static constexpr u32 blockedStateFlags1 =
        PLAYER_STATE1_HOSTILE_LOCK_ON | PLAYER_STATE1_FRIENDLY_ACTOR_FOCUS | PLAYER_STATE1_PARALLEL |
        PLAYER_STATE1_INPUT_DISABLED | PLAYER_STATE1_TALKING | PLAYER_STATE1_DEAD | PLAYER_STATE1_HANGING_OFF_LEDGE |
        PLAYER_STATE1_CLIMBING_LEDGE | PLAYER_STATE1_CLIMBING_LADDER | PLAYER_STATE1_FIRST_PERSON |
        PLAYER_STATE1_CHARGING_SPIN_ATTACK | PLAYER_STATE1_SHIELDING | PLAYER_STATE1_ON_HORSE |
        PLAYER_STATE1_USING_BOOMERANG | PLAYER_STATE1_BOOMERANG_THROWN | PLAYER_STATE1_DAMAGED |
        PLAYER_STATE1_IN_WATER | PLAYER_STATE1_IN_ITEM_CS | PLAYER_STATE1_IN_CUTSCENE | PLAYER_STATE1_ITEM_IN_HAND |
        PLAYER_STATE1_START_CHANGING_HELD_ITEM | PLAYER_STATE1_GETTING_ITEM | PLAYER_STATE1_CARRYING_ACTOR |
        PLAYER_STATE1_SWINGING_BOTTLE;
    if (player->stateFlags1 & blockedStateFlags1) {
        return;
    }

    // Hold dash speed; never slow the player down if something faster is already happening
    // (e.g. the roll chained from the initial A press).
    if (player->linearVelocity < SPRINT_SPEED) {
        player->linearVelocity = SPRINT_SPEED;
    }
}

void RegisterSprint() {
    COND_HOOK(OnPlayerUpdate, CVAR_SPRINT_VALUE, OnPlayerUpdateSprint);
}

static RegisterShipInitFunc initFunc(RegisterSprint, { CVAR_SPRINT_NAME });
