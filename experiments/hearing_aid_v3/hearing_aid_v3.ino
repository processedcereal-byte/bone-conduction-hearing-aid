// v3 (rebuilt from notes): 200 Hz high-pass, 4 kHz low-pass, noise gate, GAIN 2.
// Both mics mixed, same sound to both amps.
#include <driver/i2s.h>
#include <math.h>

#define PIN_BCLK 14
#define PIN_WS   15
#define PIN_MIC  32
#define PIN_AMP  22
const int SR = 16000;
const float GAIN = 2.0f;
const float GATE_OPEN = 0.004f;   // gate opens above this level
const float MAX_OUT = 0.5f;       // output cap

struct Biquad {
  float b0=1,b1=0,b2=0,a1=0,a2=0,x1=0,x2=0,y1=0,y2=0;
  void lowPass(float f){float w=2*PI*f/SR,c=cosf(w),al=sinf(w)/(2*0.7071f),a0=1+al;
    b0=(1-c)/2/a0;b1=(1-c)/a0;b2=b0;a1=-2*c/a0;a2=(1-al)/a0;}
  void highPass(float f){float w=2*PI*f/SR,c=cosf(w),al=sinf(w)/(2*0.7071f),a0=1+al;
    b0=(1+c)/2/a0;b1=-(1+c)/a0;b2=b0;a1=-2*c/a0;a2=(1-al)/a0;}
  float run(float x){float y=b0*x+b1*x1+b2*x2-a1*y1-a2*y2;x2=x1;x1=x;y2=y1;y1=y;return y;}
};
Biquad hp, lp;
float env = 0, gate = 0;
int32_t buf[128];

void setup() {
  Serial.begin(115200);
  hp.highPass(200);
  lp.lowPass(4000);
  i2s_config_t cfg = {};
  cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX | I2S_MODE_TX);
  cfg.sample_rate = SR;
  cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
  cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  cfg.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
  cfg.dma_buf_count = 8;
  cfg.dma_buf_len = 64;
  cfg.tx_desc_auto_clear = true;
  i2s_driver_install(I2S_NUM_0, &cfg, 0, NULL);
  i2s_pin_config_t pins = {};
  pins.bck_io_num = PIN_BCLK;
  pins.ws_io_num = PIN_WS;
  pins.data_in_num = PIN_MIC;
  pins.data_out_num = PIN_AMP;
  i2s_set_pin(I2S_NUM_0, &pins);
}

void loop() {
  size_t n, w;
  i2s_read(I2S_NUM_0, buf, sizeof(buf), &n, portMAX_DELAY);
  for (int i = 0; i < n / 8; i++) {
    float l = (buf[2*i]   >> 8) / 8388608.0f;
    float r = (buf[2*i+1] >> 8) / 8388608.0f;
    float x = lp.run(hp.run((l + r) * 0.5f));
    float a = fabsf(x);
    env += (a - env) * (a > env ? 0.02f : 0.002f);       // level follower
    float target = env > GATE_OPEN ? 1.0f : 0.0f;         // noise gate
    gate += (target - gate) * 0.01f;
    float y = x * GAIN * gate;
    if (y >  MAX_OUT) y =  MAX_OUT;
    if (y < -MAX_OUT) y = -MAX_OUT;
    int32_t s = (int32_t)(y * 2147483000.0f);
    buf[2*i] = s;
    buf[2*i+1] = s;
  }
  i2s_write(I2S_NUM_0, buf, n, &w, portMAX_DELAY);
}
