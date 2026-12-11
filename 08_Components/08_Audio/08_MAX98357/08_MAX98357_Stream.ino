#include "Arduino.h"
#include "WiFi.h"
#include "Audio.h"

#define I2S_BCLK 5
#define I2S_LRC 6
#define I2S_DOUT 4

const char* ssid = "Nightingale_IoT";
const char* password = "1122334455";

//#define URL "http://stream.radioparadise.com/mp3-128"
//#define URL "https://ice1.somafm.com/groovesalad-128-mp3"
//#define URL "https://22893.live.streamtheworld.com/938NOW_SC"
#define URL "https://22893.live.streamtheworld.com/YES933_SC?dist=radiosingapore"
#define URL "https://22403.live.streamtheworld.com/GOLD905_SC"
#define URL "https://playerservices.streamtheworld.com/api/livestream-redirect/KISS_92_SC"
#define URL "https://28103.live.streamtheworld.com/988_FMAAC.aac"
//#define URL "http://playerservices.streamtheworld.com/api/livestream-redirect/883JIAAAC.aac"



Audio audio;

void audioInfo(Audio::msg_t m) {
  Serial.printf("[AUDIO] %s: %s\n", m.s, m.msg);
}


void setup() {

  Serial.begin(115200);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected");

  audio.setPinout(
    I2S_BCLK,
    I2S_LRC,
    I2S_DOUT);

  audio.setVolume(17);  // default 0...21
  Audio::audio_info_callback = audioInfo;


  bool result = audio.connecttohost(URL);


  Serial.print("Streaming from:");
  Serial.println(URL);
}

void loop() {

  audio.loop();
}