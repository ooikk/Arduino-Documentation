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

<img width="544" height="336" alt="image" src="https://github.com/user-attachments/assets/a33f0e30-7e0c-4ffb-9a87-d7dbe4502343" />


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

<img width="487" height="312" alt="image" src="https://github.com/user-attachments/assets/d694f064-6c5b-47d9-b39d-2b40eb737c16" />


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
#define BUZZER_PIN  15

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



## 7. About the specific Taobao buzzer you supplied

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

---





# 12085 Electromagnetic Passive Buzzer (16 Ω, 3–12 V, 2048 Hz)


<img width="585" height="551" alt="image" src="https://github.com/user-attachments/assets/4b3a3030-5ee9-47e0-9c89-8557a5dd015d" />


This is an important distinction because it changes the hardware driver circuit and the way we should interface it with the ESP32-S3.

The product specification indicates a 16 Ω coil, a DC operating voltage range of 3–12 V and a resonant frequency of 2048 Hz.

## 1. Identifying your buzzer


<img width="540" height="540" alt="image" src="https://github.com/user-attachments/assets/a88637f8-469f-4b73-98de-712404a35610" />


[eboxtao.com](https://www.eboxtao.com/risym-universal-passive-buzzer-electromagnetic-impedance-16-ohm-ac-3v-5v-12v-5-pcs.html)

Here is the translation of the Chinese specifications in your photograph.

| Chinese specification | English / interpretation |
|---|---|
| 普通款 | Standard version |
| 16R | 16 Ω coil resistance |
| 3V–12V通用 | Suitable for 3–12 V operation |
| 线圈直流阻抗 | Coil DC resistance |
| 16Ω | 16 Ω |
| 峰值电压 | Peak voltage |
| DC3V–12V | DC 3–12 V |
| 谐振频率 | Resonant frequency |
| 2048Hz | 2048 Hz |
| 声压 | Sound pressure |
| ≥80dB (10cm测试) | At least 80 dB, measured at 10 cm |
| 连续寿命 | Continuous/intermittent operating life |
| 间歇发声≥1000小时 | At least 1,000 hours under intermittent operation |
| 工作温度 | Operating temperature |
| -20°C–+70°C | Operating temperature range |

The image also identifies the two terminals:

- **+** = Positive terminal
- **−** = Negative terminal

*Identified: Electromagnetic buzzer*

The strongest indication is the specified 16 Ω DC coil resistance. A bare piezoelectric element normally behaves predominantly as a capacitor and does not have this kind of low DC resistance.

## 2. Internal construction and operating physics

Your buzzer uses electromagnetic induction to produce mechanical vibration.

Its likely internal construction consists of:

<img width="70%" height="auto" alt="image" src="https://github.com/user-attachments/assets/a6919bd9-fee1-4b6d-a930-052d0c94d955" />


[arrow.com](https://www.arrow.com/en/research-and-events/articles/buzzer-basics-technologies-tones-and-drive-circuits)

| Component | Function |
|---|---|
| Electromagnetic coil | Generates a magnetic field when current flows |
| Permanent magnet | Provides a permanent magnetic field |
| Magnetic core | Concentrates the magnetic flux |
| Metal diaphragm | Vibrates to produce sound |
| Resonance chamber | Amplifies the sound |

The exact internal arrangement cannot be confirmed from the external photograph alone, but this is the typical construction of an electromagnetic buzzer.

### 2.1 How does it generate sound?

The operating principle is based on the magnetic force generated by an electrical current.

When current flows through the coil:

1. The coil generates a magnetic field.
2. The magnetic field interacts with the permanent magnet.
3. A magnetic force acts on the movable diaphragm.
4. The diaphragm moves.
5. When the current changes, the magnetic force changes.
6. The diaphragm vibrates, producing sound waves.

<img width="60%" height="auto" alt="image" src="https://github.com/user-attachments/assets/6d1e451d-40fe-42a7-8af1-30c55c687ce6" />


[developer.aliyun.com](https://developer.aliyun.com/article/1316731)

The fundamental relationship is:

$F=BIL$

Where:

- $F$ = Magnetic force (simplified conductor model)
- $B$ = Magnetic flux density
- $I$ = Current through the conductor
- $L$ = Effective conductor length

The actual force in your buzzer depends on its magnetic circuit, coil geometry and diaphragm construction.

### 2.2 Why does it need a changing electrical signal?

A constant DC current produces a relatively constant magnetic field.

The diaphragm moves towards its magnetic equilibrium position, but it does not continue vibrating at an audible frequency.

To produce continuous sound, we need to repeatedly change the coil current.

For your buzzer, the specified resonant frequency is:

$f_r=2048\text{ Hz}$

The corresponding period is:

$\displaystyle T=\frac{1}{2048}$

$T\approx488.28\ \mu s$

At 50% duty cycle:

- ON time = approximately 244.14 µs
- OFF time = approximately 244.14 µs

This produces a repeating electrical excitation at 2048 Hz.

#### Why is 2048 Hz important?

It is the manufacturer's stated resonant frequency. Operating near this frequency should provide efficient mechanical vibration and good sound output.

It is not necessarily the only frequency at which the buzzer can operate.

## 3. Electrical characteristics and current requirements

This is where your buzzer differs significantly from a piezoelectric buzzer.

The specified coil resistance is:

$R=16\ \Omega$

Using Ohm's law, we can estimate the DC current:

$\displaystyle I=\frac{V}{R}$

| Supply voltage | Theoretical DC current | Theoretical DC power |
|---:|---:|---:|
| 3 V | 187.5 mA | 0.56 W |
| 5 V | 312.5 mA | 1.56 W |
| 9 V | 562.5 mA | 5.06 W |
| 12 V | 750 mA | 9.00 W |

*Do not connect directly to ESP32 GPIO*

These are theoretical steady-state DC values, not the actual operating current when driven with a 2048 Hz waveform.

The coil also has inductance, so its current does not change instantaneously.

Its electrical behaviour can be approximated by:

$\displaystyle V=Ri+L\frac{di}{dt}$

Where:

- $R$ = Coil resistance
- $L$ = Coil inductance
- $i$ = Instantaneous coil current

The actual current depends on coil inductance, supply voltage, frequency and duty cycle.

**Important:** Do not apply continuous DC to this buzzer. Use an oscillating drive signal and follow the manufacturer's voltage limits.

## 4. Hardware interface with ESP32-S3

For your 16 Ω electromagnetic buzzer, I recommend using an external N-channel logic-level MOSFET.

The ESP32-S3 GPIO should control the MOSFET gate, not supply the buzzer current.

### 4.1 Recommended circuit: N-channel MOSFET driver

<img width="50%" height="auto" alt="image" src="https://github.com/user-attachments/assets/dce01943-5c45-48f7-87d2-c00cab5ed3a1" />


[preprints.org](https://www.preprints.org/manuscript/202504.0961)

The circuit connections are:

| Component | Connection |
|---|---|
| Buzzer positive (+) | External +5 V |
| Buzzer negative (−) | MOSFET Drain |
| MOSFET Source | GND |
| MOSFET Gate | ESP32 GPIO 15 through 100 Ω |
| Gate pull-down | 10 kΩ to GND |
| Flyback diode cathode | Buzzer positive |
| Flyback diode anode | Buzzer negative / MOSFET Drain |
| ESP32 GND | External supply GND |

Suitable components:

| Component | Example |
|---|---|
| MOSFET | AO3400A |
| Alternative MOSFET | IRLZ44N (larger than necessary) |
| Flyback diode | 1N5819 or SS14 |
| Gate resistor | 100 Ω |
| Gate pull-down | 10 kΩ |
| Supply | Regulated 5 V |

The AO3400A is a logic-level MOSFET suitable for low-voltage GPIO control, subject to checking its gate-drive specifications.

Another example using 2N2222 diode.

<img width="60%" height="auto" alt="image" src="https://github.com/user-attachments/assets/4ff613d2-a0bc-494f-a1d4-1d7d03673ee5" />

**Wiring Diagram:**

<img width="463" height="353" alt="image" src="https://github.com/user-attachments/assets/b79eb2e8-d99f-40ff-9f65-c188dbca9e95" />

For 16Ω buzzer, max current will be 5/(200 + 16) A = 23mA. Below the spec of max 30mA.

2N2222 NPN Diode:

<img width="489" height="248" alt="image" src="https://github.com/user-attachments/assets/8d847efd-ef1c-4552-bc27-8bef36b1a6b1" />

Rectifier Diodes (1N4007):

<img width="479" height="369" alt="image" src="https://github.com/user-attachments/assets/5115b01f-8eb0-4466-b25b-ee719e5e7240" />


### 4.2 Why do we need a flyback diode?

This is particularly important for your electromagnetic buzzer.

The coil is an inductor.

An inductor resists changes in current. When the MOSFET switches OFF, the magnetic field collapses and generates a voltage spike.

The relationship is:

$\displaystyle V_L=L\frac{di}{dt}$

This voltage can damage the MOSFET.

The flyback diode provides an alternative path for the inductive current when the MOSFET turns OFF.

<img width="70%" height="auto" alt="image" src="https://github.com/user-attachments/assets/7f187c80-fcbd-4bb4-b85a-34e5715821ce" />


[electronics.stackexchange.com](https://electronics.stackexchange.com/questions/146499/relays-flyback-diode-is-it-necessary)

The diode must be connected in reverse polarity during normal operation:

- Cathode to +5 V.
- Anode to the MOSFET Drain.

This prevents the diode from conducting during normal operation but allows it to conduct when the inductive voltage reverses.

Note that this is a low-side unipolar switching arrangement. The diode also affects how quickly the coil current decays, so the actual waveform across the coil will not be a perfectly symmetrical bipolar square wave.

## 5. ESP32 software control

Now that we have identified your buzzer as electromagnetic, we can use the ESP32-S3 LEDC peripheral to generate the required square wave.

The software does not need to generate the magnetic field directly. It generates a PWM signal that controls the MOSFET.

The MOSFET switches the buzzer current.

### 5.1 Hardware and software relationship

<img width="60%" height="auto" alt="image" src="https://github.com/user-attachments/assets/0c30a6d5-a24e-44c9-8c12-1ebff7d07713" />


```text
Arduino application
  Select frequency and duration
          |
          v
ESP32-S3 LEDC peripheral
  Generate 2048 Hz PWM signal
          |
          v
N-channel MOSFET
  Switch the buzzer coil current
          |
          v
16 Ω electromagnetic buzzer
  Magnetic force → diaphragm vibration → sound
```

### 5.2 Arduino-ESP32 3.x example

Using your Arduino-ESP32 3.3.12 environment:

```cpp
#define BUZZER_PIN  15

#define BUZZER_FREQ 2048
#define PWM_RES     10

void setup() {

  Serial.begin(115200);

  // Configure LEDC
  ledcAttach(BUZZER_PIN,
             BUZZER_FREQ,
             PWM_RES);

  Serial.println("Buzzer initialized");
}

void loop() {

  // Generate 2048 Hz
  ledcWriteTone(BUZZER_PIN, BUZZER_FREQ);

  Serial.println("Buzzer ON");
  delay(1000);

  // Stop sound
  ledcWriteTone(BUZZER_PIN, 0);

  Serial.println("Buzzer OFF");
  delay(1000);
}
```

This produces a one-second beep followed by a one-second pause.

### 5.3 Change the frequency

You can experiment with different frequencies:

```cpp
ledcWriteTone(BUZZER_PIN, 500);
delay(1000);

ledcWriteTone(BUZZER_PIN, 1000);
delay(1000);

ledcWriteTone(BUZZER_PIN, 2048);
delay(1000);

ledcWriteTone(BUZZER_PIN, 3000);
delay(1000);
```

Listen to the differences.

You should find that the sound output changes with frequency. The loudest output should generally be near the mechanical resonance, although the exact result depends on the driver and buzzer.

### 5.4 Does changing PWM duty cycle control volume?

Yes, it can affect the sound output, but it is not a linear volume control.

With LEDC, you can experiment with:

```cpp
// Configure 2048 Hz
ledcAttach(BUZZER_PIN, 2048, 10);

// 50% duty cycle
ledcWrite(BUZZER_PIN, 512);

// 25% duty cycle
ledcWrite(BUZZER_PIN, 256);

// 75% duty cycle
ledcWrite(BUZZER_PIN, 768);
```

For an inductive load, duty cycle also changes the average coil current and the magnetic excitation.

Be aware that the flyback diode affects the current waveform, so actual acoustic output needs to be measured or tested.

For initial experiments, I recommend keeping the duty cycle at 50%.

## 6. Recommended ESP32-S3 experiment

I suggest using the following configuration for your first hardware experiment.

### Initial test configuration

| Parameter | Value |
|---|---|
| Buzzer | 16 Ω electromagnetic |
| Supply voltage | 5 V |
| ESP32 GPIO | GPIO 15 |
| Driver | AO3400A MOSFET |
| PWM frequency | 2048 Hz |
| Duty cycle | 50% |
| Flyback diode | SS14 |
| Sound duration | 1 second |

*Recommended starting point*

Do not assume the buzzer's 3–12 V specification means it should be operated at 12 V. Start at 5 V and verify the operating current and sound output.

Also, the manufacturer's wording describes a voltage range but does not provide a detailed rated-current or maximum-power specification. I would avoid prolonged operation at the upper voltage limit until that is clarified.

## 7. Important learning points for your ESP32 course

I would use this particular buzzer to teach five fundamental electronics concepts:

| Learning concept | What students learn |
|---|---|
| Electromagnetism | Electrical current generates a magnetic field |
| Inductance | A coil resists changes in current |
| Resonance | Mechanical structures vibrate efficiently at particular frequencies |
| Transistor switching | GPIO controls a higher-current external load |
| PWM / LEDC | Hardware peripherals generate periodic electrical signals |

The most important distinction to teach is:

- **Piezoelectric buzzer:** electrical field → ceramic deformation → sound.
- **Electromagnetic buzzer:** electrical current → magnetic force → diaphragm vibration → sound.

For your ESP32 Learning Lab, I recommend using this electromagnetic buzzer as the practical example for teaching transistor drivers, inductive loads, flyback protection and LEDC frequency generation. It provides a more complete electronics learning exercise than a simple piezoelectric buzzer.

---

# Happy Birthday melody - 12085 passive buzzer on ESP32 (GPIO 25)

Same wiring as `buzzer_test.ino`: GPIO 25 -> 1k resistor -> 2N2222 base, buzzer + to VCC, buzzer - to transistor collector, 1N4148 flyback diode across the buzzer. Upload, open Serial Monitor at 115200, press RESET to hear it again.

Melody: standard "Happy Birthday" in G major, 3/4 time.

- Happy birthday to you:      G  G  A  G  C  B
- Happy birthday to you:      G  G  A  G  D  C
- Happy birthday dear ...:    G  G  G' E  C  B  A
- Happy birthday to you:      F  F  E  C  D  C


> Note: the 12085 is loudest near its ~2.7 kHz resonance, so these 392-784 Hz melody notes sound quieter than the 2700 Hz test beep. That is normal - the pitches are still correct. For a louder (but higher-pitched) version, double every frequency below (one octave up).

```cpp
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
```

# Reference materials

These are useful technical references for further study:

- [Makeability Lab – ESP32 Playing Tones](https://makeabilitylab.github.io/physcomp/esp32/tone.html): Piezoelectric construction, physics and ESP32 implementation.
- [UMass – Piezo Buzzer and Knock Sensor](https://make.cs.umass.edu/uc/piezo.html?): Resonance, electrical drive and practical circuits.
- [Keyestudio – ESP32 Passive Buzzer Tutorial](https://docs.keyestudio.com/projects/KS5012/en/latest/docs/3-Arduino-Tutorial.html): Beginner-friendly hardware connection.
- [Espressif – ESP-IDF Musical Buzzer Example](https://github.com/espressif/esp-idf/blob/master/examples/peripherals/rmt/musical_buzzer/README.md): Hardware-based sound generation using RMT.
- [Arduino – `tone()` API documentation](https://docs.arduino.cc/language-reference/en/functions/advanced-io/tone/?queryID=57e1929e36675953b93f85bbc9403912): Standard Arduino tone API.
- [Arduino (Active & Passive) Buzzer Code | Piezo Buzzer (Speaker)](https://deepbluembedded.com/arduino-active-passive-buzzer/)
- [无源蜂鸣器12085阻抗16R 42R欧 交流3/5/9/12/V 12*8.5MM滴滴滴声](https://item.taobao.com/item.htm?abbucket=2&id=599544835727&mi_id=0000hEen7BfsWos-LhcqxykncMY_ClkkN7XI2hb3ucT3460&ns=1&priceTId=2140ced417958776312687530e0a2f&skuId=4849012791357&spm=a21n57.1.hoverItem.4&utparam=%7B%22aplus_abtest%22%3A%22b09eb3f72d01b6e73674dfc0a01f13ce%22%7D&xxc=qcpx): Electromagnetic (magnetic) buzzer
- [1407型压电式无源蜂鸣器 14*7mm 脚距7.5mm 低功耗压 环保 耐高温](https://item.taobao.com/item.htm?abbucket=2&id=654699102634&mi_id=0000xxKOyDcA7-CSXuAtEXAhfgB7zERUsqhMAxeWPdILL5A&ns=1&priceTId=2140ced417958776312687530e0a2f&skuId=5092332646252&spm=a21n57.1.hoverItem.21&utparam=%7B%22aplus_abtest%22%3A%22c734019c726252788dd80014476d4042%22%7D&xxc=qcpx): Piezoelectric passive buzzer
