#define BUZZER_PIN  4

void setup() {

  // Configure GPIO 15 for 2000 Hz PWM
  // 10-bit resolution
  ledcAttach(BUZZER_PIN, 2000, 10);

  // Generate a 2000 Hz tone
  ledcWriteTone(BUZZER_PIN, 2000);

}

void loop() {

  // Play 2000 Hz
  delay(1000);

  // Change frequency to 3000 Hz
  ledcWriteTone(BUZZER_PIN, 3000);
  delay(1000);

  // Stop the tone
  ledcWriteTone(BUZZER_PIN, 0);
  delay(1000);

  // Restart at 1500 Hz
  ledcWriteTone(BUZZER_PIN, 1500);
  delay(1000);
}