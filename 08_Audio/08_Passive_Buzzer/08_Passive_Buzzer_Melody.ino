#define BUZZER_PIN 4

struct Note {
  uint16_t frequency;
  uint16_t duration;
};

Note melody[] = {
  {262, 300},  // C4
  {294, 300},  // D4
  {330, 300},  // E4
  {349, 300},  // F4
  {392, 300},  // G4
  {440, 300},  // A4
  {494, 300},  // B4
  {523, 500}   // C5
};

void setup() {
  Serial.begin(115200);
}

void loop() {

  for (int i = 0; i < 8; i++) {

    tone(BUZZER_PIN,
         melody[i].frequency,
         melody[i].duration);

    delay(melody[i].duration + 50);
  }

  noTone(BUZZER_PIN);

  delay(2000);
}