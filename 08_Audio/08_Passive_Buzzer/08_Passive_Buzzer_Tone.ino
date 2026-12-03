#define BUZZER_PIN  4

void setup() {
  Serial.begin(115200);
}

void loop() {

  // Generate 2000 Hz for 500 ms
  Serial.println("2000Hz 500ms tone");
  tone(BUZZER_PIN, 2000, 500);

  delay(1000);

  // Generate 3000 Hz for 300 ms
  Serial.println("3000Hz 300ms tone");
  tone(BUZZER_PIN, 3000, 300);

  delay(1000);

  // Continuous tone
  Serial.println("2500Hz Continue tone");
  tone(BUZZER_PIN, 2500);

  delay(1000);

  // Stop the tone
  Serial.println("Stop tone");
  noTone(BUZZER_PIN);

  delay(1000);
}
