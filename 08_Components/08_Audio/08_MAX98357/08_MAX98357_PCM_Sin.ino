#include <Arduino.h>
#include "driver/i2s_std.h"
#include <math.h>

// ESP32-S3 I2S pins
#define I2S_BCLK  5
#define I2S_LRC   6
#define I2S_DOUT  4

// Audio configuration
#define SAMPLE_RATE  44100
#define TONE_SECONDS 1
#define BUFFER_SIZE  256

// PCM amplitude: 0 to 32767
// Start low; increase gradually.
#define PCM_AMPLITUDE 3000

static i2s_chan_handle_t tx_handle = NULL;

const float testFrequencies[] = {
  200.0f,
  500.0f,
  1000.0f,
  2000.0f,
  5000.0f
};

void initializeI2S()
{
  // Create I2S TX channel
  i2s_chan_config_t chan_cfg =
      I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);

  ESP_ERROR_CHECK(i2s_new_channel(
      &chan_cfg, &tx_handle, NULL));

  // Configure standard I2S format
  i2s_std_config_t std_cfg = {
    .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE),
    .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(
        I2S_DATA_BIT_WIDTH_16BIT,
        I2S_SLOT_MODE_MONO
    ),
    .gpio_cfg = {
      .mclk = I2S_GPIO_UNUSED,
      .bclk = (gpio_num_t)I2S_BCLK,
      .ws   = (gpio_num_t)I2S_LRC,
      .dout = (gpio_num_t)I2S_DOUT,
      .din  = I2S_GPIO_UNUSED,
      .invert_flags = {
        .mclk_inv = false,
        .bclk_inv = false,
        .ws_inv   = false
      }
    }
  };

  ESP_ERROR_CHECK(i2s_channel_init_std_mode(
      tx_handle, &std_cfg));

  ESP_ERROR_CHECK(i2s_channel_enable(tx_handle));
}

void playSine(float frequency, uint16_t amplitude)
{
  int16_t samples[BUFFER_SIZE];

  const uint32_t totalSamples =
      SAMPLE_RATE * TONE_SECONDS;

  uint32_t sampleIndex = 0;

  Serial.printf(
      "Playing %.0f Hz, amplitude = %u\n",
      frequency, amplitude);

  while (sampleIndex < totalSamples)
  {
    size_t samplesToWrite = BUFFER_SIZE;

    if (totalSamples - sampleIndex < BUFFER_SIZE)
      samplesToWrite = totalSamples - sampleIndex;

    for (size_t i = 0; i < samplesToWrite; i++)
    {
      float angle =
          2.0f * PI * frequency *
          sampleIndex / SAMPLE_RATE;

      samples[i] = (int16_t)(
          amplitude * sinf(angle));

      sampleIndex++;
    }

    size_t bytesWritten = 0;

    ESP_ERROR_CHECK(i2s_channel_write(
        tx_handle,
        samples,
        samplesToWrite * sizeof(int16_t),
        &bytesWritten,
        portMAX_DELAY
    ));
  }

  // Allow the final samples to finish playing
  delay(100);
}

void setup()
{
  Serial.begin(115200);
  delay(500);

  Serial.println("MAX98357A sine-wave test");

  initializeI2S();
}

void loop()
{
  for (float frequency : testFrequencies)
  {
    playSine(frequency, PCM_AMPLITUDE);

    // Short pause between test frequencies
    delay(1000);
  }

  Serial.println("Test sequence complete");
  delay(3000);
}