
#include <Arduino.h>
#include <WiFi.h>
#include "Audio.h"

// =====================================================
// WiFi configuration
// =====================================================

const char* WIFI_SSID = "Nightingale_IoT";
const char* WIFI_PASSWORD = "1122334455";

// =====================================================
// I2S pin configuration
// =====================================================

#define I2S_BCLK  5
#define I2S_LRC   6
#define I2S_DOUT  4

// =====================================================
// Audio object
// =====================================================

Audio audio;

// =====================================================
// Audio information callback
// =====================================================

void audioInfo(Audio::msg_t m) {
    Serial.printf("%s: %s\n", m.s, m.msg);
}

// =====================================================
// Setup
// =====================================================

void setup() {

    Serial.begin(115200);
    delay(1000);

    Serial.println("\nESP32-S3 INTERNET RADIO");
    Serial.println("======================");

    // Initialize WiFi
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    Serial.print("Connecting to WiFi");

    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

    Serial.println("\nWiFi connected");
    Serial.println(WiFi.localIP());

    // Initialize audio callback
    Audio::audio_info_callback = audioInfo;

    // Configure I2S
    audio.setPinout(
        I2S_BCLK,
        I2S_LRC,
        I2S_DOUT
    );

    // Initial volume: 0 to 21
    audio.setVolume(17);

    // Connect to an Internet radio stream
    const char* testURL =
        "https://frontend.streamonkey.net/landeswelle-west/stream/mp3?aggregator=web";

    Serial.println("Connecting to radio stream...");

    if (audio.connecttohost(testURL)) {
        Serial.println("Stream connection initiated.");
    } else {
        Serial.println("Unable to initiate stream.");
    }
}

// =====================================================
// Main loop
// =====================================================

void loop() {

    // Must be called continuously
    audio.loop();

    // Give other FreeRTOS tasks CPU time
    vTaskDelay(1);
}

