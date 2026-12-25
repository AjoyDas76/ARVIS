#pragma once
#include <driver/i2s_std.h>
// ESP32-C3 has one I2S port: mic and speaker share BCLK/WS (full duplex, 32-bit slots).
static i2s_chan_handle_t txCh, rxCh;
static int audioGain = 384;          // Q8 gain: 256 = full scale; set from the web page / voice

static void audioBegin() {
  i2s_chan_config_t cc = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  cc.auto_clear = true;
  ESP_ERROR_CHECK(i2s_new_channel(&cc, &txCh, &rxCh));
  i2s_std_config_t sc = {};
  sc.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(16000);
  sc.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO);
  sc.gpio_cfg.mclk = I2S_GPIO_UNUSED;
  sc.gpio_cfg.bclk = (gpio_num_t)PIN_BCLK;
  sc.gpio_cfg.ws   = (gpio_num_t)PIN_WS;
  sc.gpio_cfg.dout = (gpio_num_t)PIN_SPK_DIN;
  sc.gpio_cfg.din  = (gpio_num_t)PIN_MIC_SD;
  ESP_ERROR_CHECK(i2s_channel_init_std_mode(txCh, &sc));
  ESP_ERROR_CHECK(i2s_channel_init_std_mode(rxCh, &sc));
  i2s_channel_enable(txCh); i2s_channel_enable(rxCh);
}

static void audioRate(uint32_t hz) {
  i2s_std_clk_config_t clk = I2S_STD_CLK_DEFAULT_CONFIG(hz);
  i2s_channel_disable(txCh); i2s_channel_disable(rxCh);
  i2s_channel_reconfig_std_clock(txCh, &clk); i2s_channel_reconfig_std_clock(rxCh, &clk);
  i2s_channel_enable(txCh); i2s_channel_enable(rxCh);
}

static void audioPlay(const int16_t* pcm, size_t n) {
  int32_t out[128]; size_t done; int32_t pk = 0;
  while (n) {
    size_t k = n > 64 ? 64 : n;
    for (size_t i = 0; i < k; i++) {
      int32_t v = ((int32_t)pcm[i] * audioGain) >> 8;
      if (v > 32767) v = 32767; else if (v < -32768) v = -32768;
      if (v > pk) pk = v; else if (-v > pk) pk = -v;
      out[2 * i] = out[2 * i + 1] = v * 65536;
    }
    i2s_channel_write(txCh, out, k * 8, &done, 1000);
    pcm += k; n -= k;
  }
  spkLevel = spkLevel * 0.4f + fminf(1.0f, pk / 9000.0f) * 0.6f; spkAt = millis();
}

// reads mono samples from the left slot (INMP441 L/R -> GND); returns count
static size_t audioRead(int16_t* pcm, size_t n) {
  int32_t in[128]; size_t got = 0;
  if (n > 64) n = 64;
  i2s_channel_read(rxCh, in, n * 8, &got, 200);
  for (size_t i = 0; i < got / 8; i++) pcm[i] = constrain(in[2 * i] >> 14, -32768, 32767);
  return got / 8;
}

static void beep(int hz, int ms) {
  audioRate(16000);
  int16_t b[64]; int total = 16 * ms;
  for (int i = 0; i < total; i += 64) {
    for (int j = 0; j < 64; j++) b[j] = (((i + j) * hz * 2 / 16000) & 1) ? 6000 : -6000;
    audioPlay(b, 64);
  }
}
