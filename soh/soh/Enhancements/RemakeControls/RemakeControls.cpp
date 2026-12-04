// Remake-style item controls (Modern Item Switching), ported from RaynnCH's
// Shipwright-Android (branch build/gameplay-overhaul) and adapted to this port's
// assignable buttons: the focused item lives in the game's C-left slot, ZR (the Use
// Item row) uses it, R (the Item Next row) opens and advances the item carousel, the
// assignable Item Prev row and D-Pad left/right pick backwards, and the Put Away
// button toggles "sort by type" while the carousel is open. Holding ZL (target) also
// raises the shield, like the remake.
#include <libultraship/bridge.h>

#include "soh/cvar_prefixes.h"

#include "RemakeControls.h"
#include "soh/Enhancements/CustomButtonState.h"

extern "C" {
#include "z64.h"
#include "macros.h"
#include "variables.h"
#include "functions.h"
extern PlayState* gPlayState;

// Definidas em z_parameter.c
void Interface_LoadItemIcon1(PlayState* play, u16 button);
void func_80083108(PlayState* play);
s32 Player_InCsMode(PlayState* play);
}

#define CVAR_REMAKE_CONTROLS_NAME CVAR_ENHANCEMENT("RemakeControls")
#define CVAR_REMAKE_CONTROLS_DEFAULT 1
#define CVAR_REMAKE_CONTROLS_VALUE CVarGetInteger(CVAR_REMAKE_CONTROLS_NAME, CVAR_REMAKE_CONTROLS_DEFAULT)

// Carousel sorting: 0 = inventory slot order, 1 = grouped by type
#define CVAR_REMAKE_SORT_NAME CVAR_ENHANCEMENT("RemakeControlsSortByType")

// ---- HUD: focused item in the corner of the screen (drawn in RemakeControlsOverlay.cpp) ----
static bool sCornerHidden = false;

extern "C" int RemakeControls_IsEnabled(void) {
    return CVAR_REMAKE_CONTROLS_VALUE;
}

// Does D-Pad equip items? Yes if the old option "D-Pad equips items" is on OR modern mode is on.
extern "C" int RemakeControls_DpadEquipsActive(void) {
    return CVAR_REMAKE_CONTROLS_VALUE || CVarGetInteger(CVAR_ENHANCEMENT("DpadEquips"), 0);
}

// With the system on, the original C-left/C-down/C-right icons are no longer drawn.
extern "C" int RemakeControls_HideOriginalCButtons(void) {
    return CVAR_REMAKE_CONTROLS_VALUE;
}

extern "C" void RemakeControls_SetCornerHidden(int hidden) {
    sCornerHidden = hidden != 0;
}

bool RemakeControls_IsCornerHidden() {
    return sCornerHidden;
}

#ifndef AGE_REQ_NONE
#define AGE_REQ_NONE 9
#endif

// Does the slot item apply to Link's current age? Uses the same tables as the pause menu
// (gSlotAgeReqs and gItemAgeReqs), read live because SoH changes them in z_play.c.
static bool IsSlotUsableForCurrentAge(int slot) {
    const u8 item = gSaveContext.inventory.items[slot];
    if (item == ITEM_NONE) {
        return false;
    }
    const int slotReq = gSlotAgeReqs[slot];
    const int itemReq = gItemAgeReqs[item];
    return (slotReq == AGE_REQ_NONE || slotReq == gSaveContext.linkAge) &&
           (itemReq == AGE_REQ_NONE || itemReq == gSaveContext.linkAge);
}

// Item position in the "by type" sort (lower = appears first). Numbers are the inventory ITEM_* values
// (same as GetItemName in RemakeControlsOverlay.cpp). To change the order, just reorder this list.
static int GetItemTypeRank(int item) {
    static const u8 kTypeOrder[] = {
        // Ranged attacks and combat tools
        0x03, // Fairy Bow
        0x04, // Fire Arrow
        0x0C, // Ice Arrow
        0x12, // Light Arrow
        0x06, // Fairy Slingshot
        0x0A, // Hookshot
        0x0B, // Longshot
        0x0E, // Boomerang
        0x11, // Megaton Hammer
        // Explosives and consumables
        0x02, // Bomb
        0x09, // Bombchu
        0x00, // Deku Stick
        0x01, // Deku Nut
        0x10, // Magic Beans
        // Magias e utilidades
        0x05, // Din's Fire
        0x0D, // Farore's Wind
        0x13, // Nayru's Love
        0x0F, // Lens of Truth
        // Ocarinas
        0x07, // Fairy Ocarina
        0x08, // Ocarina of Time
        // Bottles (all contents, 0x14 to 0x20, count as one group)
        0x14,
    };
    if (item >= 0x14 && item <= 0x20) {
        item = 0x14;
    }
    for (int i = 0; i < (int)ARRAY_COUNT(kTypeOrder); i++) {
        if (kTypeOrder[i] == item) {
            return i;
        }
    }
    return 100 + item; // the rest (trade items and masks) goes at the end, by item number
}

bool RemakeControls_IsSortByType() {
    return CVarGetInteger(CVAR_REMAKE_SORT_NAME, 0) != 0;
}

// Items usable at the current age, in carousel order. On ties, slot order applies.
int RemakeControls_GetCarouselSlots(int* outSlots, int maxSlots) {
    int count = 0;
    for (int s = 0; s < (int)ARRAY_COUNT(gSaveContext.inventory.items) && count < maxSlots; s++) {
        if (IsSlotUsableForCurrentAge(s)) {
            outSlots[count++] = s;
        }
    }
    if (RemakeControls_IsSortByType()) {
        // Insertion sort (at most 24 items), stable
        for (int i = 1; i < count; i++) {
            const int slot = outSlots[i];
            const int rank = GetItemTypeRank(gSaveContext.inventory.items[slot]);
            int j = i - 1;
            while (j >= 0 && GetItemTypeRank(gSaveContext.inventory.items[outSlots[j]]) > rank) {
                outSlots[j + 1] = outSlots[j];
                j--;
            }
            outSlots[j + 1] = slot;
        }
    }
    return count;
}

// The focused item lives in the C-left slot (buttonItems[1] / cButtonSlots[0]).
// This way the HUD, ammo, the "disabled button" and all the game's usage rules work unchanged.
// Returns false if there is no valid item for the current age.
static bool CycleFocusedItem(PlayState* play, int dir) {
    int slots[ARRAY_COUNT(gSaveContext.inventory.items)];
    const int count = RemakeControls_GetCarouselSlots(slots, (int)ARRAY_COUNT(slots));
    if (count == 0) {
        return false;
    }

    // Position of the focused item in the list; if it is not in it, start from one end
    const int current = gSaveContext.equips.cButtonSlots[0];
    int idx = (dir > 0) ? -1 : count;
    for (int i = 0; i < count; i++) {
        if (slots[i] == current) {
            idx = i;
            break;
        }
    }
    idx = ((idx + dir) % count + count) % count;

    const int slot = slots[idx];
    gSaveContext.equips.cButtonSlots[0] = slot;
    gSaveContext.equips.buttonItems[1] = gSaveContext.inventory.items[slot];
    Interface_LoadItemIcon1(play, 1);
    func_80083108(play); // recalculates active/disabled buttons for the new item
    return true;
}

// Ensures the focused item is valid:
//  - nothing focused: focuses the first item in the list by itself (if there are no items, stays empty);
//  - focused item no longer usable (changed age, old save): moves to the next valid one.
static void ValidateFocusedItem(PlayState* play) {
    const int slot = gSaveContext.equips.cButtonSlots[0];
    if (slot >= (int)ARRAY_COUNT(gSaveContext.inventory.items)) {
        // Automatic focus. With no items at all, CycleFocusedItem returns false without changing anything.
        CycleFocusedItem(play, 1);
        return;
    }
    if (IsSlotUsableForCurrentAge(slot)) {
        return; // the focused item is valid
    }
    if (!CycleFocusedItem(play, 1)) {
        // No valid item: clears focus (no icon loaded, the HUD hides the slot)
        gSaveContext.equips.cButtonSlots[0] = ITEM_NONE;
        gSaveContext.equips.buttonItems[1] = ITEM_NONE;
        func_80083108(play);
    }
}

// ---- Item carousel: holding the Item Next / Item Prev button pauses the world. While
// open, those buttons (and D-Pad left / right) change the focused item and the Put Away
// button toggles "sort by type". Releasing both item buttons closes the carousel and the
// game resumes. The presses are read from the 32-bit pad, where the assignable buttons
// arrive through their control deck bindings.
static bool sCarouselOpen = false;
static bool sSortHeldPrev = false;

static bool CanUseCarousel(PlayState* play) {
    return gSaveContext.gameMode == GAMEMODE_NORMAL && play->msgCtx.msgMode == MSGMODE_NONE &&
           play->gameOverCtx.state == GAMEOVER_INACTIVE && play->transitionMode == TRANS_MODE_OFF &&
           play->transitionTrigger == TRANS_TRIGGER_OFF && !Player_InCsMode(play);
}

// Pause menu cursor sound, played on each item change in the carousel.
static void PlayCarouselCursorSound() {
    Audio_PlaySoundGeneral(NA_SE_SY_CURSOR, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                         &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
}

// Called by Play_Update (z_play.c), right after isPaused is computed.
// Returns 1 if the world should stay frozen this frame.
extern "C" int RemakeControls_UpdateCarousel(PlayState* play, int isPaused) {
    if (!CVAR_REMAKE_CONTROLS_VALUE || isPaused || !CanUseCarousel(play)) {
        sCarouselOpen = false;
        return 0;
    }

    // The assignable buttons arrive in the pad: Item Next opens the carousel and picks
    // the next item, Item Prev the previous one. While the carousel is open, D-Pad
    // left / right also pick and the Put Away button toggles "sort by type".
    const Input* input = &play->state.input[0];
    const bool prevPress = CHECK_BTN_ANY(input->press.button, BTN_CUSTOM_ITEM_PREV) ||
                           (sCarouselOpen && CHECK_BTN_ANY(input->press.button, BTN_DLEFT));
    const bool nextPress = CHECK_BTN_ANY(input->press.button, BTN_CUSTOM_ITEM_NEXT) ||
                           (sCarouselOpen && CHECK_BTN_ANY(input->press.button, BTN_DRIGHT));
    const bool held = CHECK_BTN_ANY(input->cur.button, BTN_CUSTOM_ITEM_NEXT | BTN_CUSTOM_ITEM_PREV);

    // The press that opens the carousel only opens it: the focused item stays the same. Later presses change it.
    bool justOpened = false;
    if (!sCarouselOpen) {
        if (!(CHECK_BTN_ANY(input->press.button, BTN_CUSTOM_ITEM_PREV) ||
              CHECK_BTN_ANY(input->press.button, BTN_CUSTOM_ITEM_NEXT))) {
            return 0;
        }
        sCarouselOpen = true;
        justOpened = true;
        ValidateFocusedItem(play); // ensures a focused item already on first open
    }

    if (!held) {
        sCarouselOpen = false;
        sSortHeldPrev = false;
        return 0;
    }

    // The Put Away button toggles the sort. The focused item stays the same; only the strip order changes.
    const bool sortHeld = CustomButtonHeld(BTN_CUSTOM_PUT_AWAY);
    if (sortHeld && !sSortHeldPrev) {
        CVarSetInteger(CVAR_REMAKE_SORT_NAME, RemakeControls_IsSortByType() ? 0 : 1);
        PlayCarouselCursorSound();
    }
    sSortHeldPrev = sortHeld;

    if (justOpened) {
        return 1;
    }

    if (prevPress) {
        if (CycleFocusedItem(play, -1)) {
            PlayCarouselCursorSound();
        }
    } else if (nextPress) {
        if (CycleFocusedItem(play, 1)) {
            PlayCarouselCursorSound();
        }
    }
    return 1;
}

bool RemakeControls_IsCarouselOpen() {
    return sCarouselOpen;
}

bool RemakeControls_IsSlotUsable(int slot) {
    return IsSlotUsableForCurrentAge(slot);
}

// Called by Player_Update (z_player.c) on Link's local copy of the input.
extern "C" void RemakeControls_ModifyPlayerInput(Input* input) {
    if (!CVAR_REMAKE_CONTROLS_VALUE) {
        return;
    }

    // ZL (Z) aims and also raises the shield, like Z+R in the original.
    if (CHECK_BTN_ANY(input->cur.button, BTN_Z)) {
        input->cur.button |= BTN_R;
    }
    if (CHECK_BTN_ANY(input->press.button, BTN_Z)) {
        input->press.button |= BTN_R;
    }

    if (gPlayState == nullptr) {
        return;
    }

    ValidateFocusedItem(gPlayState);

    // ZR (the Use Item row) uses the focused item: the game sees a plain C-left.
    // While the carousel is open the world is frozen, so this never fires mid-pick.
    if (CHECK_BTN_ANY(input->cur.button, BTN_CUSTOM_USE_ITEM)) {
        input->cur.button |= BTN_CLEFT;
    }
    if (CHECK_BTN_ANY(input->press.button, BTN_CUSTOM_USE_ITEM)) {
        input->press.button |= BTN_CLEFT;
    }
}
