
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

#define I2S_BCLK 5
#define I2S_LRC 6
#define I2S_DOUT 4

// =====================================================
// Audio object and settings
// =====================================================

Audio audio;

int audioVolume = 17;
String currentURL = "https://frontend.streamonkey.net/landeswelle-west/stream/mp3?aggregator=web";

// Serial input
String serialInput = "";
const size_t MAX_URL_LENGTH = 512;

// =====================================================
// Audio information callback
// =====================================================

void audioInfo(Audio::msg_t m) {
  Serial.printf("[AUDIO] %s: %s\n", m.s, m.msg);
}

// =====================================================
// URL validation
// =====================================================

bool isValidStreamURL(const String& url) {

  // Check URL length
  if (url.length() == 0 || url.length() > MAX_URL_LENGTH) {
    return false;
  }

  // Check protocol
  int protocolLength = 0;

  if (url.startsWith("https://")) {
    protocolLength = 8;
  } else if (url.startsWith("http://")) {
    protocolLength = 7;
  } else {
    return false;
  }

  // Extract hostname
  int hostStart = protocolLength;
  int hostEnd = url.indexOf('/', hostStart);

  if (hostEnd == -1) {
    hostEnd = url.indexOf('?', hostStart);
  }

  if (hostEnd == -1) {
    hostEnd = url.length();
  }

  String hostname = url.substring(hostStart, hostEnd);

  // Hostname must not be empty
  if (hostname.length() == 0) {
    return false;
  }

  // Reject spaces and invalid hostname characters
  for (size_t i = 0; i < hostname.length(); i++) {
    char c = hostname[i];

    bool valid =
      (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '-' || c == ':' || c == '[' || c == ']';

    if (!valid) {
      return false;
    }
  }

  // Reject hostname beginning or ending with a dot
  if (hostname.startsWith(".") || hostname.endsWith(".")) {
    return false;
  }

  return true;
}

// =====================================================
// Start a new stream
// =====================================================

void startStream(const String& url) {

  Serial.println();
  Serial.println("[STREAM] Starting new stream...");
  Serial.println(url);

  // Stop previous stream only after URL validation
  audio.stopSong();

  currentURL = url;

  if (audio.connecttohost(currentURL.c_str())) {
    Serial.println("[STREAM] Connection initiated.");
  } else {
    Serial.println("[STREAM] Unable to initiate connection.");
  }
}

// =====================================================
// Process Serial input
// =====================================================

void processSerialInput() {

  while (Serial.available()) {

    char c = Serial.read();

    // End of input
    if (c == '\n' || c == '\r') {

      if (serialInput.length() == 0) {
        continue;
      }

      serialInput.trim();

      Serial.println();
      Serial.print("[INPUT] URL: ");
      Serial.println(serialInput);

      if (isValidStreamURL(serialInput)) {
        Serial.println("[INPUT] URL format accepted.");
        startStream(serialInput);
      } else {
        Serial.println("[ERROR] Invalid URL.");
        Serial.println("Use http:// or https:// followed by a hostname.");
        Serial.println("[STREAM] Existing stream remains unchanged.");
      }

      serialInput = "";

      Serial.println();
      Serial.println("Enter another stream URL:");
    } else {

      if (serialInput.length() < MAX_URL_LENGTH) {
        serialInput += c;
      } else {
        serialInput = "";
        Serial.println("[ERROR] URL too long. Input discarded.");
      }
    }
  }
}

// =====================================================
// Setup
// =====================================================

void setup() {

  Serial.begin(115200);
  delay(1000);

  Serial.println("\nESP32-S3 INTERNET RADIO TEST");
  Serial.println("===========================");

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
  audio.setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);

  // Initial volume: 0 to 21
  audio.setVolume(audioVolume);

  // Start default station
  Serial.println("\nStarting default station...");
  startStream(currentURL);

  Serial.println();
  Serial.println("Enter a stream URL to change station.");
  Serial.println("Example:");
  Serial.println("https://frontend.streamonkey.net/landeswelle-west/stream/mp3?aggregator=web");
}

// =====================================================
// Main loop
// =====================================================

void loop() {

  static unsigned long lastBufferReport = 0;

  // Must be called continuously
  audio.loop();

  // Handle Serial input
  processSerialInput();

  // Buffer monitoring
  if (millis() - lastBufferReport >= 5000) {

    lastBufferReport = millis();

    size_t filled = audio.inBufferFilled();
    size_t total = audio.getInBufferSize();

    float percentage = total > 0
                         ? (float)filled / total * 100.0
                         : 0.0;

    Serial.printf("[BUFFER] %.1f%%\n", percentage);

    Serial.printf(
      "[BUFFER] Filled: %lu | Free: %lu | Total: %lu\n",
      (unsigned long)filled,
      (unsigned long)audio.inBufferFree(),
      (unsigned long)total);
  }

  // Give other FreeRTOS tasks CPU time
  vTaskDelay(1);
}
