// Simple hearing aid: both mics averaged -> both transducers.
// No filters, no gate, no extras. Just mic -> gain -> speaker.
#include <driver/i2s.h>

#define BCLK 14
#define WS   15
#define MIC  32
#define AMP  22

const float GAIN    = 20.0;   // too quiet? raise it. Squealing? lower it.
const float MAX_OUT = 0.3;    // safety cap (0..1), keep low for repaired transducers

float prevIn = 0, prevOut = 0;

void setup() {
  Serial.begin(115200);
  i2s_config_t cfg = {};
  cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX | I2S_MODE_TX);
  cfg.sample_rate = 16000;
  cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
  cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  cfg.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
  cfg.dma_buf_count = 8;
  cfg.dma_buf_len = 64;
  cfg.tx_desc_auto_clear = true;
  i2s_driver_install(I2S_NUM_0, &cfg, 0, NULL);

  i2s_pin_config_t pins = {};
  pins.bck_io_num = BCLK;
  pins.ws_io_num = WS;
  pins.data_in_num = MIC;
  pins.data_out_num = AMP;
  i2s_set_pin(I2S_NUM_0, &pins);
}

void loop() {
  int32_t buf[128];
  size_t n, w;
  i2s_read(I2S_NUM_0, buf, sizeof(buf), &n, portMAX_DELAY);
  for (int i = 0; i < n / 8; i++) {
    float x = ((buf[2 * i] >> 8) + (buf[2 * i + 1] >> 8)) / 16777216.0f;  // average of both mics
    float y = x - prevIn + 0.995f * prevOut;                              // remove DC offset
    prevIn = x; prevOut = y;
    y *= GAIN;
    if (y >  MAX_OUT) y =  MAX_OUT;
    if (y < -MAX_OUT) y = -MAX_OUT;
    int32_t s = (int32_t)(y * 2147483000.0f);
    buf[2 * i]     = s;   // left amp
    buf[2 * i + 1] = s;   // right amp
  }
  i2s_write(I2S_NUM_0, buf, n, &w, portMAX_DELAY);
}
