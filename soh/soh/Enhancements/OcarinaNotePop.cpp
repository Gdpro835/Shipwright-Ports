#include <libultraship/bridge.h>
#include "soh/Enhancements/game-interactor/GameInteractor_Hooks.h"
#include "soh/ShipInit.hpp"

extern "C" {
#include <z64.h>
#include "functions.h"
#include "variables.h"
#include "macros.h"
extern PlayState* gPlayState;

// code_800EC960.c: raw pitch of the note currently sounding (2/5/9/0xB/0xE), 0xFF = none.
// It lives on the audio thread, but a byte read is fine here: worst case the visual
// reacts one frame late.
extern u8 sCurOcarinaBtnVal;
}

#define CVAR_NOTE_POP_NAME CVAR_SETTING("CustomOcarina.NotePop")
#define CVAR_NOTE_POP_DEFAULT 1
#define CVAR_NOTE_POP_VALUE CVarGetInteger(CVAR_NOTE_POP_NAME, CVAR_NOTE_POP_DEFAULT)

// Ocarina of Time Switch 2 remake touch: each time Link sounds a note, a faint magical
// "pop" appears in the air around him. The remake's pop is a small circle of air that
// expands and fades; here it is made with the game's own expanding water-ripple rings
// (the white translucent ones Link's landing makes in water), spawned in mid air around
// Link while he holds the ocarina. Two staggered rings per note; higher notes pop
// slightly smaller. Works for button notes, Touch Overlay notes and microphone notes
// alike, and is Android/desktop independent.
//
// The effect is spawned from the game thread (OnPlayerUpdate), reading the note value
// the audio thread publishes; a change away from 0xFF starts a note, returning to 0xFF
// re-arms the trigger so the same note can be played again.

static void SpawnOcarinaNotePop(Player* player) {
    // Rings encircle Link at the ocarina's height (mouth level).
    Vec3f pos = player->actor.world.pos;
    pos.y += (gSaveContext.linkAge == LINK_AGE_CHILD) ? 34.0f : 46.0f;

    // Higher notes pop slightly smaller, like a short breath on a real ocarina.
    s16 noteIdx;
    switch (sCurOcarinaBtnVal & 0x1F) {
        case 2:
            noteIdx = 0;
            break;
        case 5:
            noteIdx = 1;
            break;
        case 9:
            noteIdx = 2;
            break;
        case 0xB:
            noteIdx = 3;
            break;
        case 0xE:
            noteIdx = 4;
            break;
        default:
            noteIdx = 2;
            break;
    }
    s16 radiusMax = (s16)(260 - 20 * noteIdx);

    EffectSsGRipple_Spawn(gPlayState, &pos, 60, radiusMax, 0);
    EffectSsGRipple_Spawn(gPlayState, &pos, 40, radiusMax - 40, 5);
}

static void OnPlayerUpdateNotePop() {
    if (gPlayState == nullptr) {
        return;
    }

    Player* player = GET_PLAYER(gPlayState);
    if (player == nullptr) {
        return;
    }

    static u8 sLastSeenNote = 0xFF;
    u8 cur = sCurOcarinaBtnVal;

    if (cur == 0xFF) {
        // Note released (or nothing playing): re-arm the trigger.
        sLastSeenNote = 0xFF;
        return;
    }
    if (cur == sLastSeenNote) {
        // Same note still sounding.
        return;
    }
    sLastSeenNote = cur;

    SpawnOcarinaNotePop(player);
}

void RegisterOcarinaNotePop() {
    COND_HOOK(OnPlayerUpdate, CVAR_NOTE_POP_VALUE, OnPlayerUpdateNotePop);
}

static RegisterShipInitFunc initFunc(RegisterOcarinaNotePop, { CVAR_NOTE_POP_NAME });
