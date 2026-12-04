// Happy Birthday melody - 12085 passive buzzer on ESP32 (GPIO 25)
// Same wiring as buzzer_test.ino: GPIO 25 -> 1k resistor -> 2N2222 base,
// buzzer + to VCC, buzzer - to transistor collector, 1N4148 flyback diode
// across the buzzer. Upload, open Serial Monitor at 115200, press RESET
// to hear it again.
//
// Melody: standard "Happy Birthday" in G major, 3/4 time.
//   Happy birthday to you:      G  G  A  G  C  B
//   Happy birthday to you:      G  G  A  G  D  C
//   Happy birthday dear ...:    G  G  G' E  C  B  A
//   Happy birthday to you:      F  F  E  C  D  C
//
// Note: the 12085 is loudest near its ~2.7 kHz resonance, so these
// 392-784 Hz melody notes sound quieter than the 2700 Hz test beep.
// That is normal - the pitches are still correct. For a louder (but
// higher-pitched) version, double every frequency below (one octave up).

#define BUZZER_PIN 4
#define PITCH 1

// Note frequencies in Hz
#define NOTE_G4 392*PITCH
#define NOTE_A4 440*PITCH
#define NOTE_B4 494*PITCH
#define NOTE_C5 523*PITCH
#define NOTE_D5 587*PITCH
#define NOTE_E5 659*PITCH
#define NOTE_F5 698*PITCH
#define NOTE_G5 784*PITCH

// One beat (quarter note) in milliseconds - change for faster/slower
const int BEAT_MS = 400;

const int melody[] = {
  // Happy birthday to you
  NOTE_G4, NOTE_G4, NOTE_A4, NOTE_G4, NOTE_C5, NOTE_B4,
  // Happy birthday to you
  NOTE_G4, NOTE_G4, NOTE_A4, NOTE_G4, NOTE_D5, NOTE_C5,
  // Happy birthday dear ...
  NOTE_G4, NOTE_G4, NOTE_G5, NOTE_E5, NOTE_C5, NOTE_B4, NOTE_A4,
  // Happy birthday to you
  NOTE_F5, NOTE_F5, NOTE_E5, NOTE_C5, NOTE_D5, NOTE_C5
};

// Duration of each note in quarter-beats: 3 = dotted quarter,
// 1 = eighth, 4 = quarter, 8 = half. Same order as melody[] above.
const int beats[] = {
  3, 1, 4, 4, 4, 8,
  3, 1, 4, 4, 4, 8,
  3, 1, 4, 4, 4, 4, 8,
  3, 1, 4, 4, 4, 8
};

const char *noteNames[] = {
  "G4", "G4", "A4", "G4", "C5", "B4",
  "G4", "G4", "A4", "G4", "D5", "C5",
  "G4", "G4", "G5", "E5", "C5", "B4", "A4",
  "F5", "F5", "E5", "C5", "D5", "C5"
};

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  delay(500);
  Serial.println("Happy Birthday - playing...");
  playHappyBirthday();
  Serial.println("Done. Press RESET to play again.");
}

void loop() {
  // Empty - re-upload or press RESET to replay.
}

void playHappyBirthday() {
  int notes = sizeof(melody) / sizeof(melody[0]);
  for (int i = 0; i < notes; i++) {
    int noteMs = beats[i] * BEAT_MS / 4;  // quarter-beat units to ms
    Serial.print(noteNames[i]);
    Serial.print(" (");
    Serial.print(melody[i]);
    Serial.print(" Hz, ");
    Serial.print(noteMs);
    Serial.println(" ms)");
    tone(BUZZER_PIN, melody[i]);
    delay(noteMs * 9 / 10);  // sound for 90% of the note...
    noTone(BUZZER_PIN);
    delay(noteMs / 10);      // ...then a short gap before the next note
  }
}
