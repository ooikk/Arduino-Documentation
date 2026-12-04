#define BUZZER_PIN 4

void beep(unsigned long duration) {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(duration);

  digitalWrite(BUZZER_PIN, LOW);
  delay(100);
}

void setup() {
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
}

void loop() {
  // Short beep
  beep(100);

  delay(500);

  // Long beep
  beep(500);

  delay(1000);

  // Three short beeps
  for (int i = 0; i < 3; i++) {
    beep(100);
  }

  delay(2000);
}