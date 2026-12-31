// Bone-conduction hearing aid: mic -> amp passthrough
// Left mic (L/R to GND) -> left amp, right mic (L/R to 3V3) -> right amp
// Pins: BCLK GPIO14, WS/LRC GPIO15, mic data GPIO32, amp data GPIO22

#include <driver/i2s.h>

#define I2S_PORT     I2S_NUM_0
#define PIN_BCLK     14
#define PIN_WS       15
#define PIN_MIC_DATA 32
#define PIN_AMP_DATA 22

const int SAMPLE_RATE = 16000;

// START LOW. Raise slowly (4 -> 8 -> 16) once it works.
float GAIN = 4.0;

// true  = both mics mixed, same sound in BOTH transducers
// false = true stereo: left mic -> left side only, right mic -> right side only
bool MIX_TO_BOTH = true;

// Level meter on Serial Monitor so you can see both channels working
unsigned long lastPrint = 0;
float peak[2] = {0, 0};

const int FRAMES = 64;            // small buffer = low delay, so your voice won't echo
int32_t buf[FRAMES * 2];          // stereo: L, R, L, R...

// DC-blocking filter state (removes the mic's constant offset)
float xPrev[2] = {0, 0};
float yPrev[2] = {0, 0};

void setup() {
  Serial.begin(115200);

  i2s_config_t cfg = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX | I2S_MODE_TX),
    .sample_rate = SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
    .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 4,
    .dma_buf_len = FRAMES,
    .use_apll = false,
    .tx_desc_auto_clear = true,
    .fixed_mclk = 0
  };

  i2s_pin_config_t pins = {
    .mck_io_num = I2S_PIN_NO_CHANGE,
    .bck_io_num = PIN_BCLK,
    .ws_io_num = PIN_WS,
    .data_out_num = PIN_AMP_DATA,
    .data_in_num = PIN_MIC_DATA
  };

  i2s_driver_install(I2S_PORT, &cfg, 0, NULL);
  i2s_set_pin(I2S_PORT, &pins);
  i2s_zero_dma_buffer(I2S_PORT);

  Serial.println("Passthrough running. Gain = " + String(GAIN));
}

void loop() {
  size_t bytesRead = 0;
  i2s_read(I2S_PORT, buf, sizeof(buf), &bytesRead, portMAX_DELAY);
  int samples = bytesRead / sizeof(int32_t);

  for (int i = 0; i + 1 < samples; i += 2) {
    float y[2];
    for (int ch = 0; ch < 2; ch++) {
      float x = (float)buf[i + ch];
      // DC blocker
      y[ch] = x - xPrev[ch] + 0.995f * yPrev[ch];
      xPrev[ch] = x;
      yPrev[ch] = y[ch];
      if (fabs(y[ch]) > peak[ch]) peak[ch] = fabs(y[ch]);
    }

    if (MIX_TO_BOTH) {
      float m = (y[0] + y[1]) * 0.5f;
      y[0] = m;
      y[1] = m;
    }

    for (int ch = 0; ch < 2; ch++) {
      // Gain + clip so it never wraps around into loud crackle
      float out = y[ch] * GAIN;
      if (out >  2147483000.0f) out =  2147483000.0f;
      if (out < -2147483000.0f) out = -2147483000.0f;
      buf[i + ch] = (int32_t)out;
    }
  }

  // Print mic levels twice a second: tap each mic, its number should jump
  if (millis() - lastPrint > 500) {
    Serial.printf("Mic slot 0: %8.0f   Mic slot 1: %8.0f\n", peak[0] / 65536.0f, peak[1] / 65536.0f);
    peak[0] = peak[1] = 0;
    lastPrint = millis();
  }

  size_t bytesWritten = 0;
  i2s_write(I2S_PORT, buf, bytesRead, &bytesWritten, portMAX_DELAY);
}
