#pragma once

#ifndef __cplusplus
#include <stdbool.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

// Indicadores visuais do ocarina por microfone. Chame uma vez por frame, DENTRO de um frame do ImGui
// (ex.: em DrawElement de uma janela). Só desenha enquanto o ocarina está em uso no jogo.
//   micEnabled:  "Microphone Ocarina Playback" está ligado
//   showStreaks: faixas de luz cruzando a tela (só aparecem se micEnabled)
//   showStatus:  ícone de microfone no topo da tela (ligado/desligado)
void MicOcarinaOverlay_Draw(bool micEnabled, bool showStreaks, bool showStatus);

// SoH: remake-style burst of light ribbons when the player sounds an ocarina note
// (buttons, Touch Overlay or microphone alike). noteIdx: 0..4 (D4..D5); the sharp (0x80)
// and flat (0x40) modifiers are masked away. Thread-safe: queues the burst for the
// next frame, the ribbons themselves are spawned on the draw thread.
void MicOcarinaOverlay_NoteStreak(int noteIdx);

#ifdef __cplusplus
}
#endif
