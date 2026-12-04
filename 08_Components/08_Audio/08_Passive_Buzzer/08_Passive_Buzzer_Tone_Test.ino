// 12085 passive electromagnetic buzzer test — ESP32
// Circuit: GPIO 25 -> 1k resistor -> 2N2222 base; buzzer + to VCC
// (3.3 V or 5 V), buzzer - to transistor collector; 1N4148 flyback
// diode across the buzzer (cathode to VCC, anode to collector).
// Common GND between ESP32 and buzzer supply.
// Passive buzzer: needs a square wave (~2.7 kHz typical), DC alone
// will not beep it. tone() is used here as it works across Arduino
// core 3.x and 4.0 (LEDC API changed in 4.0).

const int BUZZER_PIN = 25;

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);

  // Part 1: plain beep at the typical resonant frequency
  Serial.println("Beeping at 2700 Hz, 500 ms on / 500 ms off...");
  for (int i = 0; i < 4; i++) {
    tone(BUZZER_PIN, 2700);
    delay(500);
    noTone(BUZZER_PIN);
    delay(500);
  }

  // Part 2: frequency sweep to find the loudest (resonant) point
  Serial.println("Sweeping 2000 -> 4000 Hz in 100 Hz steps...");
  for (int freq = 2000; freq <= 4000; freq += 100) {
    Serial.print("Frequency: ");
    Serial.print(freq);
    Serial.println(" Hz");
    tone(BUZZER_PIN, freq);
    delay(300);
  }
  noTone(BUZZER_PIN);
  Serial.println("Sweep done. Use the loudest frequency as the resonant frequency.");
}

void loop() {
  // Nothing to repeat; re-upload to run the test again.
}
