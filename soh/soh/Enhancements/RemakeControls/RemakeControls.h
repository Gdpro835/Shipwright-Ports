#pragma once

// Remake-style item controls (Modern Item Switching), ported from RaynnCH's
// Shipwright-Android (github.com/RaynnCH/Shipwright-Android, branch
// build/gameplay-overhaul). The focused item lives in the game's C-left slot, so all
// the vanilla HUD, ammo and usage rules keep working; ZR (the assignable Use Item row)
// uses it, holding R (the assignable Item Next row) opens a remake-style item carousel
// that pauses the world while picking, and the original C buttons stay out of the HUD.
//
#include "z64.h"

// C-linked functions: also called by z_parameter.c, z_play.c and z_player.c.
#ifdef __cplusplus
extern "C" {
#endif
// Is the remake controls system on (CVar)?
int RemakeControls_IsEnabled(void);
// Should D-Pad equip items? (modern mode on OR the "D-Pad equips items" option on)
int RemakeControls_DpadEquipsActive(void);
// 1 = the original HUD should not draw the C buttons (the focused item moves to the corner of the screen)
int RemakeControls_HideOriginalCButtons(void);
// Called by Interface_Draw every frame: is the HUD hiding the C buttons right now (paused / quest tab)?
void RemakeControls_SetCornerHidden(int hidden);
// Called by z_play.c, right after isPaused is computed. Returns 1 if the world should
// stay frozen this frame (the item carousel is open).
int RemakeControls_UpdateCarousel(PlayState* play, int isPaused);
// Called by Player_Update (z_player.c) on Link's local copy of the input: routes the
// assignable Use Item button to the focused item and ZL to target + shield.
void RemakeControls_ModifyPlayerInput(Input* input);
#ifdef __cplusplus
}
#endif

// Carousel item state (RemakeControls.cpp), C++ only.
#ifdef __cplusplus
bool RemakeControls_IsCornerHidden();
bool RemakeControls_IsCarouselOpen();
// Does the item in this inventory slot apply to Link's current age?
bool RemakeControls_IsSlotUsable(int slot);
// Inventory slots shown in the carousel, already in the current order (default = slot order, or "by type").
// Fills outSlots (up to maxSlots) and returns how many there are. L/R and the on-screen strip use this same list.
int RemakeControls_GetCarouselSlots(int* outSlots, int maxSlots);
// Is "by type" sorting on? (toggled with the Put Away button while the carousel is open)
bool RemakeControls_IsSortByType();

// Carousel item strip (RemakeControlsOverlay.cpp).
// Call once per frame, from inside Draw() of a host window WITHOUT a frame (no ImGui::Begin).
// Draws directly on a screen layer: there is no window, title or X for the player to close it.
// Also draws the focused item in the top-right corner (replaces the C buttons on the HUD).
void RemakeControlsOverlay_Draw();
#endif
