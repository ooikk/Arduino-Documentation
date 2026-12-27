// Module_5_Assessment-PIR.ino
// PIR sensor HC-SR501
/*
  ESP32-S3 PIR Motion Detection

  PIR OUT  -> GPIO 40
  PIR VCC  -> 5.0V
  PIR GND  -> GND
*/

#if defined(CONFIG_IDF_TARGET_ESP32S3)
#define PIR_PIN 40
#elif defined(ESP32)
#define PIR_PIN 18
#elif defined(ESP8266)
#define PIR_PIN D5
#else
// Fail here, at the header, instead of later with
// "sensorPin was not declared in this scope".
#error "No settings for this board - select ESP32-S3, ESP32 or ESP8266 in Tools > Board"
#endif


int pirState = LOW;
int lastPirState = LOW;

void setup() {
  Serial.begin(115200);

  pinMode(PIR_PIN, INPUT);

  Serial.println("PIR Motion Detection");
  Serial.println("Allow sensor to initialize...");

  delay(10000);  // PIR stabilization period

  Serial.println("PIR sensor ready.");
}

void loop() {

  pirState = digitalRead(PIR_PIN);



  if (pirState == HIGH && lastPirState == LOW) {
    Serial.println("PIR High");
    Serial.println("Motion detected!");
  }

  else if (pirState == LOW && lastPirState == HIGH) {
    Serial.println("PIR Low");
    Serial.println("Motion stopped.");
  }

  lastPirState = pirState;

  delay(500);
}
