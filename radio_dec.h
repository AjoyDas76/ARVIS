#pragma once
// MP3 / AAC-LC decoding of a byte buffer with the Helix decoders in src/helix (no Arduino code in this file).
#include <stdint.h>
#include <string.h>
#include "src/helix/libhelix-mp3/mp3dec.h"
#include "src/helix/libhelix-aac/aacdec.h"

#define RD_PCM_MAX 2304                      // samples (both channels) of the largest frame

struct RadioDec {
  HMP3Decoder mp3 = nullptr;
  HAACDecoder aac = nullptr;
  bool begin(bool isAac) { if (isAac) aac = AACInitDecoder(); else mp3 = MP3InitDecoder(); return aac || mp3; }
  void end() { if (mp3) MP3FreeDecoder(mp3); if (aac) AACFreeDecoder(aac); mp3 = nullptr; aac = nullptr; }

  // Takes one frame from the front of buf (len is reduced). Returns the number of PCM samples written,
  // 0 when something was skipped (call again), -1 when more data is needed.
  int step(uint8_t* buf, size_t& len, int16_t* pcm, int& rate, int& channels) {
    if (len < 16) return -1;
    int off = mp3 ? MP3FindSyncWord(buf, (int)len) : AACFindSyncWord(buf, (int)len);
    if (off < 0) { buf[0] = buf[len - 1]; len = 1; return -1; }   // no frame start: keep only the last byte
    if (off > 0) { len -= off; memmove(buf, buf + off, len); }
    unsigned char* p = buf; int left = (int)len, err;
    if (mp3) err = MP3Decode(mp3, &p, &left, pcm, 0); else err = AACDecode(aac, &p, &left, pcm);
    if (err == (mp3 ? (int)ERR_MP3_INDATA_UNDERFLOW : (int)ERR_AAC_INDATA_UNDERFLOW)) return -1;
    size_t used = len - (size_t)left;
    int samples = 0;
    if (!err) {
      if (mp3) { MP3FrameInfo i; MP3GetLastFrameInfo(mp3, &i); samples = i.outputSamps; rate = i.samprate; channels = i.nChans; }
      else { AACFrameInfo i; AACGetLastFrameInfo(aac, &i); samples = i.outputSamps; rate = i.sampRateOut; channels = i.nChans; }
    } else if (!(mp3 && err == ERR_MP3_MAINDATA_UNDERFLOW)) used = 1;     // bad frame: move one byte and search again
    if (!used) used = 1;
    len -= used; memmove(buf, buf + used, len);
    return samples;
  }
};
