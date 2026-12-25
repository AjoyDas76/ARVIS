#pragma once
// Reaction sounds: plays the recorded sound for each expression (sfx_data.h, from ARVIS_sounds_A_v4.zip).
// Non-blocking: sfxPump() runs from loop(); it uses the existing I2S output and volume (audio.h is untouched).
#include <driver/i2s_std.h>
#include "sfx_data.h"
static_assert(sizeof(SFX_WAVES) / sizeof(SFX_WAVES[0]) == MOOD_COUNT, "one entry per mood");

static bool sfxOn = true, sfxBusy = false, sfxEnding = false;
static bool (*sfxBlocked)() = nullptr;                    // true while the internet radio owns the speaker
static const SfxWave* sfxCur = nullptr;
static uint32_t sfxPos = 0, sfxQuiet = 0;
static int32_t sfxPend[128]; static size_t sfxPendBytes = 0, sfxPendOff = 0;   // one block = 64 stereo frames = 512 bytes

static void sfxStop() { if (sfxBusy) sfxQuiet = millis() + 400; sfxBusy = false; sfxPendBytes = 0; }
static void sfxPlay(int mood) {
  if (!sfxOn || (sfxBlocked && sfxBlocked()) || mood < 0 || mood >= MOOD_COUNT || !SFX_WAVES[mood].p) return;
  audioRate(16000);
  sfxCur = &SFX_WAVES[mood]; sfxPos = 0; sfxPendBytes = 0; sfxEnding = false; sfxBusy = true;
  sfxQuiet = millis() + 400;                              // the speaker shakes the board: motion is ignored meanwhile
}
static void sfxPump() {                                  // call every loop(); never blocks
  if (!sfxBusy) return;
  for (int g = 0; g < 8; g++) {
    if (sfxPendBytes) {
      size_t w = 0; i2s_channel_write(txCh, (uint8_t*)sfxPend + sfxPendOff, sfxPendBytes, &w, 0);
      sfxPendOff += w; sfxPendBytes -= w; if (sfxPendBytes) return;
    }
    if (sfxEnding) { sfxBusy = false; sfxQuiet = millis() + 400; return; }
    for (int i = 0; i < 64; i++) {
      int32_t v = 0;
      if (sfxPos < sfxCur->n) {
        v = sfxCur->p[sfxPos];
        uint32_t rem = sfxCur->n - sfxPos;                // 1 ms fade in and out: no clicks
        if (sfxPos < 16) v = v * (int32_t)sfxPos / 16; else if (rem < 16) v = v * (int32_t)rem / 16;
      }
      sfxPos++;
      v = (v * (audioGain * 3 / 4)) >> 8;                 // follows the volume setting (files are already loud)
      if (v > 24000) v = 24000 + (v - 24000) / 4; else if (v < -24000) v = -24000 + (v + 24000) / 4;   // soft limiter
      if (v > 32767) v = 32767; else if (v < -32768) v = -32768;
      sfxPend[2 * i] = sfxPend[2 * i + 1] = v * 65536;
    }
    sfxPendBytes = sizeof(sfxPend); sfxPendOff = 0;
    if (sfxPos >= sfxCur->n) sfxEnding = true;
  }
}
