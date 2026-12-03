#include <libultraship/bridge.h>
#include "soh/Enhancements/game-interactor/GameInteractor_Hooks.h"
#include "soh/Enhancements/CustomButtonState.h"
#include "soh/ShipInit.hpp"

extern "C" {
#include <z64.h>
#include "functions.h"
#include "variables.h"
#include "macros.h"
extern PlayState* gPlayState;

// z_player.c: runs the vanilla item-use machinery for the given item (same call the
// C-button item path in Player_ProcessItemButtons makes).
void Player_UseItem(PlayState* play, Player* player, s32 item);
// z_player.c (non-static): returns the item equipped on button index 0=B, 1=C-Left,
// 2=C-Down, 3=C-Right, 4..7=D-pad (only with DpadEquips), honouring special states.
s32 Player_GetItemOnButton(PlayState* play, s32 index);
}

#define CVAR_USE_ITEM_NAME CVAR_ENHANCEMENT("UseItem")
#define CVAR_USE_ITEM_DEFAULT 1
#define CVAR_USE_ITEM_VALUE CVarGetInteger(CVAR_USE_ITEM_NAME, CVAR_USE_ITEM_DEFAULT)

// Use Item from the Ocarina of Time Switch 2 remake: ZR uses the equipped item the way
// the N64 C-buttons did. It uses the dedicated assignable Use Item button
// (BTN_CUSTOM_USE_ITEM, default-bound to the Touch Overlay's Guide button, which the
// ZR touch button sends). The bitmask sits above the 16-bit N64 pad, so it never
// collides with the shield (R) or targeting (ZL), and the button can be rebound in the
// input editor's Buttons list. The button uses the item on the most recently used C
// slot, falling back to the first equipped C slot (Left, Down, Right). The feature is
// Android-only; the checkbox lives in Settings > Touch Controls and it is on by default.

#ifdef __ANDROID__
// C-slot button indexes into Player_GetItemOnButton: 1 = C-Left, 2 = C-Down, 3 = C-Right.
static s32 sLastUsedItemSlot = 1;

static bool ItemSlotHasItem(PlayState* play, s32 slot) {
    s32 item = Player_GetItemOnButton(play, slot);
    return item != ITEM_NONE && item < ITEM_NONE_FE;
}

static void OnPlayerUpdateUseItem() {
    if (gPlayState == nullptr) {
        return;
    }

    Player* player = GET_PLAYER(gPlayState);
    if (player == nullptr) {
        return;
    }

    // Track which C slot the player used last, so ZR repeats it.
    Input* input = &gPlayState->state.input[0];
    if (CHECK_BTN_ALL(input->press.button, BTN_CLEFT)) {
        sLastUsedItemSlot = 1;
    }
    if (CHECK_BTN_ALL(input->press.button, BTN_CDOWN)) {
        sLastUsedItemSlot = 2;
    }
    if (CHECK_BTN_ALL(input->press.button, BTN_CRIGHT)) {
        sLastUsedItemSlot = 3;
    }

    // The assignable Use Item button (BTN_CUSTOM_USE_ITEM) = the ZR button of the
    // touch layout (item channel).
    static bool sUseItemHeldPrev = false;
    bool useItemHeld = CustomButtonHeld(BTN_CUSTOM_USE_ITEM);
    bool useItemPressed = useItemHeld && !sUseItemHeldPrev;
    sUseItemHeldPrev = useItemHeld;
    if (!useItemPressed) {
        return;
    }

    // Guarded like the vanilla C-button item path: no blocked states, nothing while the
    // ocarina is out (C buttons play notes there), and nothing without an equipped item.
    static constexpr u32 blockedStateFlags1 =
        PLAYER_STATE1_HOSTILE_LOCK_ON | PLAYER_STATE1_FRIENDLY_ACTOR_FOCUS | PLAYER_STATE1_PARALLEL |
        PLAYER_STATE1_INPUT_DISABLED | PLAYER_STATE1_TALKING | PLAYER_STATE1_DEAD | PLAYER_STATE1_HANGING_OFF_LEDGE |
        PLAYER_STATE1_CLIMBING_LEDGE | PLAYER_STATE1_CLIMBING_LADDER | PLAYER_STATE1_FIRST_PERSON |
        PLAYER_STATE1_ON_HORSE | PLAYER_STATE1_DAMAGED | PLAYER_STATE1_IN_ITEM_CS | PLAYER_STATE1_IN_CUTSCENE |
        PLAYER_STATE1_SWINGING_BOTTLE | PLAYER_STATE1_CARRYING_ACTOR;
    if (player->stateFlags1 & blockedStateFlags1) {
        return;
    }

    if (gPlayState->msgCtx.ocarinaMode != OCARINA_MODE_00 && gPlayState->msgCtx.ocarinaMode != OCARINA_MODE_04) {
        return;
    }

    s32 slot = sLastUsedItemSlot;
    if (!ItemSlotHasItem(gPlayState, slot)) {
        if (!ItemSlotHasItem(gPlayState, 1) && !ItemSlotHasItem(gPlayState, 2) && !ItemSlotHasItem(gPlayState, 3)) {
            return;
        }
        // Fall back to the first equipped C slot (Left, Down, Right).
        slot = 0;
        do {
            slot++;
        } while (!ItemSlotHasItem(gPlayState, slot));
    }

    s32 item = Player_GetItemOnButton(gPlayState, slot);
    if (item == ITEM_NONE || item >= ITEM_NONE_FE) {
        return;
    }
    if (!GameInteractor_Should(VB_CHANGE_HELD_ITEM_AND_USE_ITEM, true, item)) {
        return;
    }

    sLastUsedItemSlot = slot;
    player->heldItemButton = (s8)slot;
    Player_UseItem(gPlayState, player, item);
}
#endif

void RegisterUseItem() {
#ifdef __ANDROID__
    COND_HOOK(OnPlayerUpdate, CVAR_USE_ITEM_VALUE, OnPlayerUpdateUseItem);
#endif
}

static RegisterShipInitFunc initFunc(RegisterUseItem, { CVAR_USE_ITEM_NAME });
