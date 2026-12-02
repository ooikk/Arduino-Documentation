# Passive Buzzer – Construction, Physics, Hardware Interface and Software Control

A passive buzzer is an electro-acoustic transducer that converts an electrical alternating signal into sound. Unlike an active buzzer, it does not contain an internal oscillator that automatically generates a fixed-frequency tone.

For your ESP32-S3 projects, a passive buzzer is particularly useful because you can control:

- Sound frequency (pitch)
- Tone duration
- Sound intensity (to a limited extent)
- Musical notes and melodies
- Alarm patterns and notification sounds

The most important concept is that a passive buzzer needs an externally generated AC-like electrical signal, normally a square wave, to produce sound.

I will explain its physical construction first, then the electrical interface and ESP32 software implementation.

## 1. What is inside a passive buzzer?

There are two important types of passive buzzer construction:

- **Piezoelectric buzzer** – uses a piezoelectric ceramic element that physically bends when voltage is applied.
- **Electromagnetic (magnetic) buzzer** – uses an electrical coil and a metal diaphragm that vibrates when current flows through the coil.

Both require an external oscillating signal, but their electrical characteristics and driver circuits are different.

### 1.1 Piezoelectric passive buzzer

<img width="476" height="483" alt="image" src="https://github.com/user-attachments/assets/155fb27b-be90-4198-9396-7dbb0ccae04d" />


<img width="50%" height="auto" alt="image" src="https://github.com/user-attachments/assets/fe402584-f5e0-40c4-93bf-8215b93a389e" />


<img width="600" height="387" alt="image" src="https://github.com/user-attachments/assets/4485bc74-18e7-4131-afff-cc402f61f1c3" />


The typical construction consists of:

| Component | Function |
|---|---|
| Metal diaphragm | Thin brass or stainless-steel vibrating plate |
| Piezoelectric ceramic | Produces mechanical deformation when voltage is applied |
| Electrodes | Apply voltage across the ceramic |
| Adhesive layer | Bonds ceramic to the metal diaphragm |
| Resonance cavity | Amplifies sound through acoustic resonance |
| Housing | Protects the components and directs sound |

The piezoelectric ceramic is normally bonded to a thin metal diaphragm. The combination behaves like a small mechanical vibrating system.

### 1.2 Electromagnetic passive buzzer

<img width="600" height="400" alt="image" src="https://github.com/user-attachments/assets/183dbb45-e67d-4ac5-bd22-e0276deea91a" />


<img width="582" height="419" alt="image" src="https://github.com/user-attachments/assets/fc859741-cd25-4eb0-8d78-6ed21a6cbad9" />


<img width="588" height="577" alt="image" src="https://github.com/user-attachments/assets/f5cfdde6-6fbd-48d1-a270-57f42892b5fb" />




Its construction is different:

| Component | Function |
|---|---|
| Electromagnetic coil | Produces a magnetic field when current flows |
| Permanent magnet | Provides a static magnetic field |
| Metal diaphragm | Vibrates under magnetic force |
| Magnetic core | Concentrates the magnetic field |
| Housing | Provides mechanical support and acoustic resonance |

When the current through the coil changes direction or magnitude, the magnetic force changes. This moves the diaphragm and produces sound.

**Important distinction:** A piezoelectric buzzer behaves primarily like a capacitor, whereas an electromagnetic buzzer behaves primarily like an inductive electrical load.

This difference is important when designing the ESP32 driver circuit.

## 2. Basic physics behind the piezoelectric buzzer

The operating principle is called the **piezoelectric effect**.

### 2.1 What is the piezoelectric effect?

Certain crystalline materials have a special property:

- Apply mechanical pressure and they generate an electrical voltage. This is the **direct piezoelectric effect**.
- Apply an electrical voltage and they physically deform. This is the **inverse piezoelectric effect**.

A buzzer uses the inverse piezoelectric effect.

<img width="597" height="404" alt="image" src="https://github.com/user-attachments/assets/e8dbd6d6-7216-4479-8344-85d54cb8f046" />


[utmel.com](https://www.utmel.com/blog/categories/sensors/working-principles-and-applications-of-pressure-sensors)

When voltage is applied across the ceramic:

- The electric field changes the dimensions of the ceramic.
- The ceramic expands or contracts.
- Because it is bonded to a metal diaphragm, the entire structure bends.
- Removing or reversing the voltage changes the deformation.
- Repeating this process rapidly creates mechanical vibrations.

These vibrations move the surrounding air, creating sound waves.

### 2.2 Why does a passive buzzer need an AC signal?

Consider three different electrical inputs.

| Case | Input | Result |
|---|---|---|
| A | Constant LOW | No changing electric field. No sustained vibration. |
| B | Constant HIGH | The diaphragm initially deforms, possibly producing a click, but there is no continuous vibration. |
| C | Alternating square wave | Continuous deformation and vibration produce a sustained sound. |

<img width="527" height="521" alt="image" src="https://github.com/user-attachments/assets/dae383c7-6189-45c2-89fb-389b33afc0ac" />


The frequency of the electrical signal determines the vibration frequency and therefore the pitch.

For example:

| Frequency | Perceived sound |
|---:|---|
| 200 Hz | Low pitch |
| 500 Hz | Medium-low pitch |
| 1,000 Hz | Medium pitch |
| 2,000 Hz | High pitch |
| 3,000 Hz | Higher pitch |
| 4,000 Hz | Very high pitch |

The actual loudness is frequency-dependent because the buzzer has a mechanical resonant frequency.

### 2.3 Mechanical resonance

A piezoelectric buzzer is a mechanical resonator. Its diaphragm has a natural frequency at which it vibrates particularly efficiently.

For example, suppose a buzzer has a resonant frequency of 2,700 Hz:

- At 500 Hz, it may produce relatively weak sound.
- At 1,000 Hz, it may become louder.
- At 2,700 Hz, it may produce maximum sound pressure.
- At 5,000 Hz, its output may decrease again.

The exact response depends on its construction and acoustic enclosure.

This is why the manufacturer's datasheet is useful: it tells you the recommended operating frequency and sound-pressure characteristics.

## 3. Hardware interface with ESP32-S3

The electrical interface depends on whether you have a bare piezoelectric element, a bare electromagnetic buzzer, or a buzzer module containing a driver.

### 3.1 Direct GPIO connection – piezoelectric buzzer

<img width="80%" height="auto" alt="image" src="https://github.com/user-attachments/assets/d4a33f1d-c4c6-4a0a-8f15-aecac8b3ae42" />


[documents.jemrf.com](https://documents.jemrf.com/esp32-alarm-system.html)

For a small piezoelectric buzzer, the basic circuit is:

```text
ESP32-S3
              100R
GPIO  ───────/\/\/────── (+) Piezo
                           |
                           |
GND  ─────────────────── (-)
```

Typical characteristics:

| Parameter | Description |
|---|---|
| GPIO voltage | 0–3.3 V |
| Supply | GPIO output |
| Current | Mainly capacitive charging current |
| Driver | Usually not required for a small piezo |
| Resistor | 100–220 Ω is a useful starting point |
| Frequency | Typically hundreds of Hz to several kHz |

Why is a resistor useful?

A piezoelectric element behaves approximately like a capacitor. When the GPIO changes from LOW to HIGH, current flows briefly to charge the piezo capacitance.

The approximate relationship is: 

$I = C\frac{dV}{dt}$

Where:

- $I$ = charging current
- $C$ = piezo capacitance
- $\frac{dV}{dt}$ = rate of voltage change

A series resistor limits the instantaneous charging current and reduces electrical stress on the GPIO.

### 3.2 Transistor driver – higher voltage or louder output

<img width="60%" height="auto" alt="image" src="https://github.com/user-attachments/assets/da9f029e-9c3a-46c1-9acb-9b8989a82ad6" />


[docs.sunfounder.com](https://docs.sunfounder.com/projects/esp32-starter-kit/es/latest/arduino/basic_projects/ar_ac_buz.html)

When a buzzer requires a higher drive voltage or more current, use an external driver.

For an NPN transistor:

```text
             +5V
              |
          Passive
           Buzzer
              |
              C
GPIO ──1kΩ── B   NPN
              E
              |
             GND

ESP32 GND ────┘
```

The ESP32 GPIO controls the transistor rather than supplying the buzzer current directly. The transistor acts as an electronic switch.

However, there is an important difference between piezo and magnetic buzzers:

- **Piezoelectric:** The transistor switches the piezo load. A suitable discharge path may be needed, depending on the driver topology.
- **Electromagnetic:** The coil is inductive. A suitable flyback diode or other voltage-clamping protection is normally needed to protect the transistor from inductive voltage spikes.

Do not assume that a transistor circuit designed for one type is suitable for the other.

### 3.3 Electrical comparison

| Characteristic | Piezoelectric | Electromagnetic |
|---|---|---|
| Electrical model | Capacitor | Coil / inductor |
| DC current | Very small after charging | Can be substantial |
| GPIO direct drive | Often possible for small elements | Generally not recommended |
| External transistor | Optional, depending on power | Usually required |
| Flyback diode | Normally unnecessary | Normally required |
| Sound generation | Ceramic deformation | Magnetic force |
| Resonance | Mechanical | Mechanical and magnetic |

**My recommendation:** Identify the actual buzzer type before deciding on the driver. A product described simply as a passive buzzer is not enough to establish whether it is piezoelectric or electromagnetic.

## 4. Software control using ESP32

The ESP32-S3 has a hardware peripheral called **LEDC** (LED Control).

Despite its name, LEDC is not restricted to controlling LEDs. It is a hardware PWM signal generator that can also generate the square waves required by a passive buzzer.

The advantage is that the ESP32 hardware generates the waveform without requiring the CPU to continuously execute `digitalWrite()`.

### 4.1 How software generates sound

Suppose you want to generate a 2,000 Hz tone.

The ESP32 generates:

- HIGH for 250 microseconds.
- LOW for 250 microseconds.
- Repeats continuously.

The period is:

$\displaystyle T = \frac{1}{f}$

$\displaystyle T = \frac{1}{2000} = 500\ \mu s$


For a 50% duty cycle:

$T_{ON}=T_{OFF}=250\ \mu s$



<img width="50%" height="auto" alt="image" src="https://github.com/user-attachments/assets/fb483479-197a-4644-a54d-da41c2a10d13" />


[electropeak.com](https://electropeak.com/learn/how-to-use-ne555-pulse-generator-module/?srsltid=AfmBOopzRpasaoxl0LNZX4GclkpumHBJj71I4vCPyWpry7ZDRKKrqVjo)

Changing the frequency changes the pitch. Changing the duty cycle changes the waveform and can affect the acoustic output.

For a piezoelectric buzzer, 50% duty cycle is a good starting point.

### 4.2 Method 1: Arduino `tone()` and `noTone()`

This is the simplest approach.

Your Arduino-ESP32 core 3.3.12 supports `tone()` and `noTone()`.

No additional library installation is necessary.

#### Available API functions

| Function | Description |
|---|---|
| `tone(pin, frequency)` | Generate continuous sound |
| `tone(pin, frequency, duration)` | Generate sound for a specified duration |
| `noTone(pin)` | Stop generating sound |

Example:

```cpp
#define BUZZER_PIN  GPIO_NUM_15

void setup() {
  Serial.begin(115200);
}

void loop() {

  // Generate 2000 Hz for 500 ms
  tone(BUZZER_PIN, 2000, 500);

  delay(1000);

  // Generate 3000 Hz for 300 ms
  tone(BUZZER_PIN, 3000, 300);

  delay(1000);

  // Continuous tone
  tone(BUZZER_PIN, 2500);

  delay(1000);

  // Stop the tone
  noTone(BUZZER_PIN);

  delay(1000);
}
```

The duration parameter is in milliseconds.

Notice that `tone()` does not block execution for the duration of the sound. The waveform continues in hardware while your program executes other instructions.

This is useful for ESP32 applications involving Wi-Fi, sensors, displays and FreeRTOS tasks.

### 4.3 Method 2: Direct LEDC control

For more control, you can use the ESP32 LEDC API directly.

This is my preferred method when teaching how PWM and hardware peripherals work.

For Arduino-ESP32 3.x, the API changed from the older 2.x version.

Example using Arduino-ESP32 3.3.12:

```cpp
#define BUZZER_PIN  15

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
```

### 4.4 Complete Arduino-ESP32 3.x LEDC API reference

These are the main public LEDC functions relevant to buzzer control.

| API | Purpose |
|---|---|
| `ledcAttach()` | Attach a GPIO to an automatically allocated LEDC channel |
| `ledcAttachChannel()` | Attach GPIO to a specified LEDC channel |
| `ledcWrite()` | Set PWM duty cycle |
| `ledcWriteTone()` | Generate a tone at a specified frequency, with 50% duty |
| `ledcWriteNote()` | Generate a musical note using a note identifier and octave |
| `ledcChangeFrequency()` | Change the frequency of an attached GPIO |
| `ledcRead()` | Read the configured duty value |
| `ledcReadFreq()` | Read the configured PWM frequency |
| `ledcDetach()` | Detach the GPIO from LEDC |

Some important function signatures:

```cpp
bool ledcAttach(uint8_t pin,
                uint32_t freq,
                uint8_t resolution);

bool ledcAttachChannel(uint8_t pin,
                       uint32_t freq,
                       uint8_t resolution,
                       int8_t channel);

bool ledcWrite(uint8_t pin,
               uint32_t duty);

uint32_t ledcWriteTone(uint8_t pin,
                       uint32_t freq);

uint32_t ledcWriteNote(uint8_t pin,
                       note_t note,
                       uint8_t octave);

double ledcChangeFrequency(uint8_t pin,
                           uint32_t freq,
                           uint8_t resolution);

uint32_t ledcRead(uint8_t pin);

uint32_t ledcReadFreq(uint8_t pin);

bool ledcDetach(uint8_t pin);
```

A few points worth understanding:

#### A. `ledcAttach()`

Configures the PWM frequency and resolution.

For example:

```cpp
ledcAttach(15, 2000, 10);
```

The resolution is 10 bits, giving:

$2^{10}=1024$

Possible duty values are 0–1023.

#### B. `ledcWrite()`

Sets the duty cycle.

```cpp
ledcWrite(15, 512);
```

This gives approximately 50% duty cycle at the configured frequency.

#### C. `ledcWriteTone()`

Generates a square wave with approximately 50% duty cycle.

```cpp
ledcWriteTone(15, 2500);
```

This is convenient for a passive buzzer.

#### D. `ledcWriteNote()`

Allows you to specify a musical note rather than calculating its frequency yourself.

For example:

```cpp
ledcWriteNote(15, NOTE_C, 5);
```

#### E. `ledcDetach()`

Releases the LEDC association with the GPIO.

Useful when dynamically allocating LEDC resources.

>**Note:** These are the Arduino-ESP32 3.x pin-based APIs. Older 2.x tutorials use `ledcSetup()` and `ledcAttachPin()`, which were removed in 3.x. Do not mix the two API generations.

### 4.5 Method 3: Third-party Arduino libraries

You can also use dedicated libraries to simplify playing melodies.

| Library | Purpose | Typical application |
|---|---|---|
| Arduino built-in `tone()` | Basic tone generation | Beeps and alarms |
| ESP32 LEDC API | Hardware PWM control | Frequency and duty control |
| Tone32 | LEDC-based tone generation abstraction | Melodies |
| ESP32Tone | Tone generation abstraction | Multiple tone applications |
| `pitches.h` | Musical note definitions | Playing melodies |

A clarification: `pitches.h` is generally a collection of note-frequency definitions, not a complete buzzer driver library.

For your ESP32-S3 course, I would start with the built-in `tone()` API and then introduce LEDC. Students can learn the hardware peripheral without depending on an external library.

## 5. Controlling volume and frequency

Frequency and volume are two different parameters.

### 5.1 Frequency controls pitch

| Frequency | Application |
|---:|---|
| 500 Hz | Low notification |
| 1,000 Hz | Normal notification |
| 2,000 Hz | Warning |
| 2,700 Hz | Potential resonance point for some buzzers |
| 4,000 Hz | High-pitched alert |

The resonant frequency is specific to the buzzer. Do not assume every buzzer resonates at 2,700 Hz.

### 5.2 Duty cycle influences loudness

With LEDC, you can control the duty cycle:

```cpp
ledcAttach(BUZZER_PIN, 2500, 10);

// 50% duty
ledcWrite(BUZZER_PIN, 512);

// 25% duty
ledcWrite(BUZZER_PIN, 256);

// 75% duty
ledcWrite(BUZZER_PIN, 768);
```

For a piezoelectric buzzer, the voltage waveform and its AC component determine the mechanical excitation.

Changing duty cycle can change the acoustic output, but it is not a calibrated volume control. The result depends on the piezo element, driver circuit and resonance.

For a simple buzzer, 50% duty is a good starting point.

### 5.3 Playing a melody

A melody is simply a sequence of frequencies and durations.

For example:

```cpp
#define BUZZER_PIN 15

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
```

This demonstrates how software can translate musical notes into electrical signals.

## 6. Important ESP32-S3 hardware considerations

For your ESP32-S3-WROOM-1-N16R8, there are several things to consider.

| Item | Recommendation |
|---|---|
| GPIO voltage | 3.3 V logic |
| GPIO selection | Use an available output-capable GPIO |
| Direct piezo connection | Suitable for small, verified piezo elements |
| External supply | Use when required by buzzer specifications |
| Ground | Common ground between ESP32 and external driver |
| PWM generation | LEDC |
| Frequency | Start around 2–3 kHz, then test |
| Duty cycle | Start at 50% |
| Software | Arduino-ESP32 3.3.12 |

Three precautions:

- Never connect a 5 V signal directly to an ESP32 GPIO.
- Do not drive an unknown electromagnetic buzzer directly from the GPIO.
- Do not assume that every passive buzzer is piezoelectric.

### 6.1 An additional consideration: FreeRTOS

Since you are also working with FreeRTOS, avoid implementing buzzer tones using repeated `digitalWrite()` and `delayMicroseconds()` inside a task.

That approach occupies CPU time and introduces timing jitter.

Instead:

- Let LEDC generate the waveform.
- Let a FreeRTOS task manage the sequence of notes.
- Use task notifications or queues to request different sounds.

For example:

```text
          Application
               |
               v
        Buzzer Control Task
               |
               v
        LEDC Configuration
               |
               v
        ESP32-S3 GPIO
               |
               v
          Passive Buzzer
```

The LEDC hardware continues generating the waveform while the CPU performs other tasks.

## 7. Reference materials

These are useful technical references for further study:

- [Makeability Lab – ESP32 Playing Tones](https://makeabilitylab.github.io/physcomp/esp32/tone.html): Piezoelectric construction, physics and ESP32 implementation.
- [UMass – Piezo Buzzer and Knock Sensor](https://make.cs.umass.edu/uc/piezo.html?): Resonance, electrical drive and practical circuits.
- [Keyestudio – ESP32 Passive Buzzer Tutorial](https://docs.keyestudio.com/projects/KS5012/en/latest/docs/3-Arduino-Tutorial.html): Beginner-friendly hardware connection.
- [Espressif – ESP-IDF Musical Buzzer Example](https://github.com/espressif/esp-idf/blob/master/examples/peripherals/rmt/musical_buzzer/README.md): Hardware-based sound generation using RMT.
- [Arduino – `tone()` API documentation](https://docs.arduino.cc/language-reference/en/functions/advanced-io/tone/?queryID=57e1929e36675953b93f85bbc9403912): Standard Arduino tone API.

## 8. About the specific Taobao buzzer you supplied

I could not retrieve the technical specifications or internal construction of the exact Taobao listing (item 654699102634). Therefore, I would not assume it is a piezoelectric model based solely on its product title.

To establish its actual electrical interface, I would need to see the product photograph or specification.

### One important question

Does your Taobao product look like either of these?

<img width="60%" height="auto" alt="image" src="https://github.com/user-attachments/assets/dc33b92f-230c-417d-aeb9-e3724c732abe" />


**A. Bare buzzer**

Usually two terminals or wires.

<img width="60%" height="auto" alt="image" src="https://github.com/user-attachments/assets/105f3553-acce-42f9-81b7-70d67beb8299" />


**B. Buzzer module**

Usually PCB with signal, VCC and GND.

If you upload a screenshot of the Taobao product (particularly its circuit board, component markings and specifications), I can identify:

- Whether it is piezoelectric or electromagnetic.
- Its actual internal circuit and components.
- Operating voltage and current requirements.
- Whether it already includes a transistor driver.
- Exact ESP32-S3 wiring diagram.
- Appropriate GPIO and LEDC configuration.

That will allow us to produce a technically accurate hardware and software lesson for your ESP32 Learning Lab rather than relying on generic buzzer assumptions.
