# Active Buzzer — Construction, Physics, Hardware Interface and Software Control

There are two types of  **active buzzer**, DC-powered electromagnetic or piezoelectric buzzer module. Unlike a passive buzzer, an active buzzer contains an internal oscillator circuit that generates the signal needed to produce sound.

This is an important distinction when interfacing it with an ESP32-S3.

<img width="640" height="640" alt="image" src="https://github.com/user-attachments/assets/29455d56-25f9-4f64-a25f-d0e922d93728" />


[Alarms, Buzzers, and Sirens | DigiKey](https://www.digikey.ca/en/products/filter/alarms-buzzers-and-sirens/157)

## 1. What Is an Active Buzzer?

An active buzzer is an electroacoustic transducer with an internal electronic oscillator.

When you apply the correct DC voltage across its terminals, it automatically generates an audible tone.

For example:

- Apply **3.3 V DC** → buzzer sounds, if rated for 3.3 V
- Apply **5 V DC** → buzzer sounds, if rated for 5 V
- Remove the voltage → buzzer stops

The frequency is generally determined by the internal oscillator rather than the ESP32.

### Active Versus Passive Buzzer

| Characteristic | Active buzzer | Passive buzzer |
|---|---|---|
| Internal oscillator | Yes | No |
| Input | DC voltage | AC or PWM signal |
| Sound generation | Internally controlled | Externally controlled |
| Frequency control | Usually fixed | Programmable |
| ESP32 control | ON/OFF | Frequency and ON/OFF |
| Music generation | Not normally possible | Possible |
| Software complexity | Low | Higher |

**Key concept:** An active buzzer is essentially a self-oscillating sound generator. The ESP32 only needs to control its power or enable signal.

## 2. Internal Construction

An active buzzer generally contains the following components:

- **Housing:** Usually a cylindrical black plastic enclosure.
- **Diaphragm:** A thin vibrating membrane that produces sound.
- **Piezoelectric element or electromagnetic actuator:** Converts electrical energy into mechanical vibration.
- **Oscillator circuit:** Generates the periodic electrical signal.
- **Sound outlet:** Allows the generated acoustic waves to escape.
- **Electrical terminals:** Positive and negative connections.

There are two common technologies.

### 2.1 Piezoelectric Active Buzzer


<img width="60%" height="auto" alt="image" src="https://github.com/user-attachments/assets/f682d34a-ff7a-46b8-8ecb-99d30e5056be" />


A piezoelectric buzzer typically contains:

- A brass or metal diaphragm
- A piezoelectric ceramic disc bonded to the diaphragm
- An electronic oscillator circuit

The piezoelectric ceramic material changes shape when an electric field is applied. This is called the **inverse piezoelectric effect**.

When the oscillator applies an alternating voltage:

1. The electric field across the ceramic changes.
2. The ceramic expands and contracts.
3. The bonded diaphragm bends and vibrates.
4. The diaphragm pushes and pulls the surrounding air.
5. Pressure waves travel through the air and reach our ears as sound.

### 2.2 Electromagnetic Active Buzzer

<img width="60%" height="auto" alt="image" src="https://github.com/user-attachments/assets/0dada157-8554-4a3d-8ea3-1a9c15f218d4" />


An electromagnetic buzzer typically contains:

- A coil
- A magnetic core
- A permanent magnet or magnetic armature
- A flexible diaphragm
- An electronic oscillator

Its operating principle is based on electromagnetism:

1. Current flows through the coil.
2. The coil generates a magnetic field.
3. The magnetic field attracts or repels the movable magnetic element.
4. The diaphragm moves.
5. The oscillator repeatedly changes the coil current.
6. The diaphragm vibrates and generates sound.

The buzzer in your photograph cannot be conclusively identified as piezoelectric or electromagnetic from its external appearance alone. Its internal construction or datasheet is needed to distinguish them.

## 3. Basic Physics of Sound Generation

Regardless of whether the buzzer uses piezoelectric or electromagnetic technology, the underlying principle is the same:

```text
Electrical energy → Mechanical vibration → Acoustic pressure waves → Sound
```

Sound is a mechanical wave that propagates through air.

### 3.1 Frequency and Pitch

The vibration frequency determines the perceived pitch.

$f = \frac{1}{T}$

Where:

- $f$ = frequency in Hz
- $T$ = vibration period in seconds

For example:

| Frequency | Perceived sound |
|---:|---|
| 500 Hz | Low pitch |
| 1,000 Hz | Medium-low pitch |
| 2,000 Hz | Higher pitch |
| 2,500 Hz | Typical buzzer tone |
| 4,000 Hz | High pitch |

An active buzzer has an internal oscillator that determines its operating frequency. A typical active piezo buzzer might operate around 2–3 kHz.

### 3.2 Amplitude and Loudness

The amplitude of the diaphragm’s vibration affects the sound pressure level.

Sound output is commonly specified in decibels (dB), measured at a specified distance.

For example, a typical 5 V active piezo buzzer may have specifications such as:

- Supply voltage: 5 V
- Current: up to 30 mA
- Frequency: 2,400 ± 300 Hz
- Sound pressure: at least 95 dB at 10 cm

These are specifications for an example component, the **TMB12A05**, not confirmed specifications for your Taobao buzzer.

### 3.3 Why Does the Buzzer Need an Oscillator?

Consider what happens if you apply DC voltage directly to a bare piezoelectric element.

The ceramic expands or contracts when the electric field changes, but a constant DC voltage produces essentially a static displacement after the initial transition.

It will not continuously vibrate and produce a sustained tone.

The internal oscillator solves this problem by repeatedly switching the electrical signal.

<img width="60%" height="auto" alt="image" src="https://github.com/user-attachments/assets/b22a0b40-4e36-4f15-87f5-b48ef9be7226" />


The sequence is:

1. DC supply powers the oscillator.
2. Oscillator generates a periodic electrical waveform.
3. The waveform excites the piezoelectric element or electromagnetic actuator.
4. The diaphragm vibrates.
5. Sound is generated continuously.

This is why an active buzzer can produce sound simply by connecting it to a DC supply.

## 4. Hardware Interface with ESP32-S3

The next important question is:

> Can we connect the active buzzer directly to an ESP32 GPIO?

The answer depends on the buzzer’s voltage and current requirements.

### 4.1 Electrical Characteristics

An active buzzer typically has two terminals:

- **Positive (+):** DC supply
- **Negative (-):** Ground

The positive terminal is usually marked on the top sticker or housing.

Typical operating voltages include:

| Buzzer type | Typical supply |
|---|---|
| Low-voltage buzzer | 3 V |
| Logic-compatible buzzer | 3.3 V |
| Common active buzzer | 5 V |
| Industrial buzzer | 12 V |

These are examples, not interchangeable operating ranges. Always check the manufacturer’s rated and operating voltage.

The ESP32-S3 GPIO operates at **3.3 V logic** and must not be exposed to 5 V at its input/output pins.

### 4.2 Can We Drive the Buzzer Directly?

Suppose your buzzer requires:

- Supply voltage: 5 V
- Operating current: 30 mA

An ESP32 GPIO cannot provide 5 V, and 30 mA is not a sensible load to drive directly from a GPIO.

The recommended approach is to use an external transistor as a switch.

### 4.3 Recommended Circuit: NPN Transistor Driver

<img width="70%" height="auto" alt="image" src="https://github.com/user-attachments/assets/bd39e991-d348-459c-96cd-4ce4115400e8" />


Use an NPN transistor such as **2N2222** or **BC337**.

| Connection | Description |
|---|---|
| Buzzer + | External +5 V |
| Buzzer - | NPN collector |
| NPN emitter | GND |
| ESP32 GPIO | Through 1 kΩ resistor to base |
| Base | Optional 10 kΩ pull-down to GND |
| ESP32 GND | External supply GND |

The ESP32 and external 5 V power supply must share a common ground.

**How it works:**

1. GPIO = LOW: transistor is OFF; buzzer receives no current.
2. GPIO = HIGH: base current turns on the transistor.
3. Current flows from the 5 V supply through the buzzer and transistor to ground.
4. The buzzer’s internal oscillator operates and produces sound.
5. GPIO returns LOW: transistor switches OFF and sound stops.

The transistor acts as an electronic switch. It allows a low-current GPIO signal to control a higher-current load.

A logic-level N-channel MOSFET can also be used instead of the NPN transistor.

**Important:** If the buzzer is electromagnetic, check its inductive characteristics and manufacturer’s recommendations for a flyback suppression diode. A piezoelectric buzzer generally does not require this diode.

### 4.4 Why Use an External Power Supply?

Consider the following power calculation:

$P = V \times I$


For a 5 V, 30 mA buzzer:

$P = 5 \times 0.03 = 0.15\text{ W}$

The buzzer consumes **150 mW** while operating.

Using an external 5 V supply and transistor driver avoids loading the ESP32 GPIO and provides a more reliable interface.

## 5. Software Control Using Arduino IDE

One of the advantages of an active buzzer is that its software interface is very simple.

You do not need to generate an audio frequency using PWM.

The ESP32 simply switches the buzzer ON and OFF.

### 5.1 Basic Arduino Program

Assume the transistor base is connected to GPIO 4 through a 1 kΩ resistor.

```cpp
#define BUZZER_PIN 4

void setup() {
  pinMode(BUZZER_PIN, OUTPUT);

  // Initially switch off the buzzer
  digitalWrite(BUZZER_PIN, LOW);
}

void loop() {
  // Turn ON buzzer
  digitalWrite(BUZZER_PIN, HIGH);
  delay(1000);

  // Turn OFF buzzer
  digitalWrite(BUZZER_PIN, LOW);
  delay(1000);
}
```

**Expected operation:**

- Buzzer sounds for 1 second.
- Buzzer stops for 1 second.
- The sequence repeats continuously.

### 5.2 Generate Different Beep Patterns

Although an active buzzer cannot normally change its internal pitch, you can create different sound patterns by controlling its ON/OFF duration.

```cpp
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
```

### 5.3 Non-Blocking Control Using `millis()`

For an ESP32 application using FreeRTOS, Wi-Fi, sensors or other concurrent tasks, avoid using long `delay()` calls.

You can implement a non-blocking buzzer controller using `millis()`.

```cpp
#define BUZZER_PIN 4

unsigned long previousMillis = 0;
const unsigned long interval = 500;

bool buzzerState = false;

void setup() {
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
}

void loop() {
  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;

    buzzerState = !buzzerState;

    digitalWrite(BUZZER_PIN, buzzerState ? HIGH : LOW);
  }

  // Other application tasks can execute here
}
```

This approach is particularly useful when your ESP32 is simultaneously:

- Reading sensors
- Scanning a keypad
- Communicating through ESP-NOW
- Updating an LCD
- Running FreeRTOS tasks

## 6. Available Arduino Libraries and API Functions

### 6.1 Does an Active Buzzer Need a Library?

No. An active buzzer does not require a dedicated Arduino library.

The standard Arduino GPIO functions are sufficient.

| API | Purpose |
|---|---|
| `pinMode()` | Configure GPIO as OUTPUT |
| `digitalWrite()` | Switch buzzer ON or OFF |
| `digitalRead()` | Read GPIO state |
| `delay()` | Generate blocking timing intervals |
| `millis()` | Obtain elapsed milliseconds |
| `micros()` | Obtain elapsed microseconds |

These are standard Arduino core functions rather than functions belonging to a buzzer-specific library.

### 6.2 What About PWM and LEDC?

The ESP32 Arduino core provides the LEDC peripheral API.

In Arduino-ESP32 3.x, commonly used functions include:

| API | Purpose |
|---|---|
| `ledcAttach()` | Attach LEDC PWM to a GPIO |
| `ledcAttachChannel()` | Attach GPIO to a specified LEDC channel |
| `ledcWrite()` | Set PWM duty cycle |
| `ledcWriteChannel()` | Set duty cycle for a channel |
| `ledcChangeFrequency()` | Change PWM frequency |
| `ledcRead()` | Read duty cycle |
| `ledcReadFreq()` | Read PWM frequency |
| `ledcDetach()` | Detach LEDC from a GPIO |

However, these functions are generally unnecessary for a normal active buzzer.

**Important distinction:**

- **Active buzzer:** Internal oscillator determines sound frequency.
- **Passive buzzer:** External PWM frequency determines sound pitch.

If you apply a 2 kHz PWM signal to an active buzzer, you are not necessarily changing its acoustic frequency to 2 kHz. You are switching its power or enable signal at that rate, which may cause irregular operation or simply reduce its effective sound output.

For an active buzzer, use `digitalWrite()` for normal operation.

## 7. What Does the Sticker “REMOVE AFTER WASHING” Mean?

This sticker has an important purpose. It is not a decorative label or an instruction to wash the buzzer.

<img width="50%" height="auto" alt="image" src="https://github.com/user-attachments/assets/a3e92e85-10f8-46cf-888e-a4d747826417" />

The explanation is related to the industrial PCB manufacturing process.

### 7.1 PCB Manufacturing and Cleaning

When electronic components are soldered onto a printed circuit board (PCB), soldering flux is commonly used.

After soldering, flux residues and other contaminants may remain on the PCB.

In industrial manufacturing, the assembled PCB may undergo a cleaning process using:

- Water-based cleaning solutions
- Special cleaning solvents
- Spray cleaning equipment
- Other approved PCB cleaning processes

This process is commonly called **PCB washing**.

### 7.2 Why Does the Buzzer Need Protection?

The buzzer has a sound outlet that allows air pressure waves to escape.

During PCB washing, cleaning liquids, flux residues and contaminants could enter this opening.

This can potentially:

- Contaminate the diaphragm
- Affect its mechanical vibration
- Change its acoustic performance
- Reduce sound output
- Damage sensitive internal components

The sticker temporarily covers the sound outlet to protect the buzzer during the manufacturing cleaning process.


### 7.3 When Should You Remove the Sticker?

The intended sequence is:

1. Component assembly
2. Buzzer is soldered onto the PCB with the protective sticker still attached
3. PCB washing
4. PCB drying and inspection
5. Remove sticker
6. Functional testing

For your ESP32 learning projects: if you are using this buzzer on a breadboard, you do not need to wash the PCB. You can remove the sticker before testing it.

**Do not wash the buzzer itself.**

## 8. Important Practical Considerations for Your Particular Buzzer

I attempted to access your Taobao product listing (item 17021070328), but Taobao did not expose its technical specifications. Therefore, I cannot confirm its rated voltage, operating current, sound frequency or internal transducer technology.

From the photograph, I can identify these physical characteristics:

- Cylindrical black housing
- Two electrical terminals
- Polarity marking (+)
- Protective sticker marked “REMOVE AFTER WASHING”

The appearance and polarity marking are consistent with a self-driving piezoelectric buzzer, but the internal construction needs confirmation.

Before connecting it to your ESP32-S3, I recommend checking:

- Rated voltage: 3 V, 3.3 V, 5 V or another rating
- Operating voltage range
- Maximum operating current
- Operating frequency
- Sound pressure level (dB)
- Whether it is piezoelectric or electromagnetic

## 9. Summary: Active Buzzer Versus Passive Buzzer

This is the most important concept to remember when teaching ESP32 interfacing.

### Active Buzzer

- Internal oscillator
- Apply DC voltage
- Internal circuit generates oscillation
- Fixed or nearly fixed pitch
- GPIO controls ON/OFF

### Passive Buzzer

- External oscillator
- Requires an AC/PWM signal
- ESP32 generates the frequency
- Pitch can be changed
- Can generate melodies

### The Fundamental Difference

- **Active buzzer:** The oscillator is inside the buzzer.
- **Passive buzzer:** The oscillator is generated by the microcontroller or external circuit.

## 10. References and Further Reading

- [HUAYU — Why do active buzzers have the label “Remove After Washing”?](https://www.hydzelec.com/news/why-do-active-buzzer-have-the-label-remove-after-washing-on-it/)
- [Electronics Stack Exchange — “Remove After Washing” on Piezo Buzzer](https://electronics.stackexchange.com/questions/98556/remove-after-washing-on-piezo-buzzer/98557)
- [TMB12A05 Active Piezo Buzzer Specifications](https://www.electrokit.com/en/active-piezo-buzzer-95db-5vdc-pcb-12x9.5mm)
- [Kobitone Piezoelectric Buzzer Datasheet](https://xonstorage.z8.web.core.windows.net/pdf/Kobitone/5940121XON.pdf)
- [DigiKey — Alarms, Buzzers, and Sirens](https://www.digikey.ca/en/products/filter/alarms-buzzers-and-sirens/157)

**My recommendation for your ESP32 Learning Lab:** Teach active and passive buzzers together as a pair of lessons. They provide an excellent demonstration of the difference between an internally generated signal and a microcontroller-generated signal.

The next useful experiment would be to connect both types to the ESP32-S3 and use an oscilloscope to observe the electrical waveforms. This will make the difference between their internal and external oscillators very clear.

---

# TMB09A05 Active Electromagnetic Buzzer




Your component is definitively an **active electromagnetic buzzer**, not a piezoelectric buzzer.

The Chinese description explicitly says:

```text
XHX DZ-TMB09A05 有源电磁式
```

- **有源** = Active
- **电磁式** = Electromagnetic type

This means your ESP32 Learning Lab should classify this component as a **5 V active electromagnetic buzzer with an internal oscillator**.

## 1. Confirmed Component Identification

<img width="50%" height="auto" alt="image" src="https://github.com/user-attachments/assets/ed4a4ceb-0511-48e4-b746-bbd2a68072f2" />

<img width="60%" height="775" alt="image" src="https://github.com/user-attachments/assets/a93c2f4a-fd84-4d09-ac92-1cdbf3e05c5d" />

<img width="60%" height="332" alt="image" src="https://github.com/user-attachments/assets/d899322f-e92a-46c6-aa45-3c93aa5cc408" />


**Model:** [XHX DZ-TMB09A05](https://item.taobao.com/item.htm?id=17021070328&mi_id=0000P8dOxzRbPSroUipkiknC3DlKs9TnKkKU9h_R553gZ0o&pvid=e85e293c-8368-4d45-8fa1-c869330a05ec&scm=1007.54964.509742.0&skuId=4849835764780&spm=pc_detail.30350276.201876.d1.fc161eb50HSO7J&utparam=%7B%22x_object_type%22%3A%22item%22%2C%22matchType%22%3A%22MAIN_SWING_I2I%22%2C%22item_price%22%3A%220.46%22%2C%22umpCalled%22%3Atrue%2C%22pc_scene%22%3A%2220001%22%2C%22userId%22%3A2216681067462%2C%22ab_info%22%3A%2244964%23509742%23-1%23%22%2C%22tpp_buckets%22%3A%2244964%23509742%23-1%23%22%2C%22aplus_abtest%22%3A%22422286f2b9ab503b6b5ccd5b85eae5dc%22%2C%22isLogin%22%3Atrue%2C%22abid%22%3A%220%22%2C%22pc_pvid%22%3A%22e85e293c-8368-4d45-8fa1-c869330a05ec%22%2C%22isWeekLogin%22%3Afalse%2C%22rn%22%3A0%2C%22item_ecpm%22%3A0%2C%22ump_price%22%3A%220.46%22%2C%22isXClose%22%3Afalse%2C%22x_object_id%22%3A17021070328%7D&xxc=home_recommend)  
**Type:** Active electromagnetic buzzer  
**Manufacturer’s specification supplied in your image**

- Rated voltage: 5 V DC
- Rated current: 30 mA
- Operating frequency: 2700 ± 200 Hz

### Manufacturer Specifications

| Parameter | Specification |
|---|---|
| Model | TMB09A05 |
| Type | Active electromagnetic |
| Overall dimensions | 9 × 5.5 mm |
| Operating voltage | 5 V |
| Operating current | 30 mA |
| Operating frequency | 2700 ± 200 Hz |
| Pin spacing | 5.5 mm, as stated in specification |
| Housing material | PBT |
| Sound outlet diameter | 1.65 mm, from drawing |

**PBT** means polybutylene terephthalate, an engineering thermoplastic commonly used for electronic component housings.

The frequency range is:

$2500\text{ Hz} \leq f \leq 2900\text{ Hz}$

This is a relatively high-pitched audible tone.

## 2. Important Correction: Electromagnetic Versus Piezoelectric

The manufacturer’s description confirms that this buzzer uses **electromagnetic** sound generation.




### Your Buzzer: Electromagnetic

<img width="60%" height="auto" alt="image" src="https://github.com/user-attachments/assets/6bf98d5b-0243-4a52-837b-79ad206e7306" />

- Coil and magnetic element
- Magnetic force moves diaphragm
- Internal oscillator drives the coil



### Piezoelectric Buzzer

<img width="60%" height="auto" alt="image" src="https://github.com/user-attachments/assets/2dabd4e8-49b3-41e4-bf66-96473879ab14" />

- Piezoelectric ceramic
- Electric field deforms ceramic
- Diaphragm vibrates mechanically

The distinction matters because an electromagnetic buzzer has an inductive coil.

This introduces an additional consideration when designing its transistor driver: **inductive switching transients**.

## 3. How the Electromagnetic Buzzer Produces Sound

The internal construction is different from the piezoelectric version.

<img width="60%" height="auto" alt="image" src="https://github.com/user-attachments/assets/ed251a30-0b5a-4b9e-84ff-29bbb6576c5a" />

The operating sequence is:

1. Apply 5 V DC to the buzzer.
2. The internal oscillator circuit starts operating.
3. The oscillator generates an alternating electrical signal.
4. Current flows through the electromagnetic coil.
5. The coil generates a changing magnetic field.
6. The magnetic force moves the diaphragm.
7. The diaphragm vibrates at approximately 2700 Hz.
8. Air pressure variations generate audible sound.

**Important physics concept:** The electromagnetic force is related to the current flowing through the coil and the magnetic field.

For a simplified conductor in a magnetic field:

$
F = BIL\sin\theta
$

Where:

- $F$ = magnetic force
- $B$ = magnetic flux density
- $I$ = current
- $L$ = conductor length
- $\theta$ = angle between conductor and magnetic field

The actual force in the buzzer depends on its magnetic circuit and mechanical construction, but this equation illustrates the underlying electromagnetic principle.

## 4. Hardware Interface with ESP32-S3

Your confirmed electrical specifications are:

$V = 5\text{ V}, \quad I = 30\text{ mA}$

Power consumption:

$P = VI = 5 \times 0.03 = 0.15\text{ W}$

### Recommended Interface

Use an **NPN transistor driver**.

<img width="60%" height="auto" alt="image" src="https://github.com/user-attachments/assets/6f5eb34c-e72c-46b1-9803-81a833e62ea2" />

[SunFounder ESP32 Starter Kit — Beep Project](https://docs.sunfounder.com/projects/esp32-starter-kit/es/latest/arduino/basic_projects/ar_ac_buz.html)

### Recommended Connections

| Component | Connection |
|---|---|
| Buzzer positive (+) | External 5 V |
| Buzzer negative (−) | NPN collector |
| NPN emitter | GND |
| ESP32 GPIO 4 | 1 kΩ resistor to transistor base |
| Transistor base | 10 kΩ pull-down to GND |
| ESP32 GND | External 5 V supply GND |

Suitable transistor examples include **2N2222** and **BC337**.

The 1 kΩ base resistor provides approximately:

$I_B = \frac{3.3 - 0.7}{1000} = 2.6\text{ mA}$

This is a reasonable base drive for switching a 30 mA load with an appropriately selected transistor.

**Electromagnetic load consideration:** Unlike a bare piezoelectric element, your buzzer contains an electromagnetic coil. Inductive switching can produce voltage transients. Follow the buzzer manufacturer’s suppression recommendations; do not assume that a flyback diode is required or appropriate across an internally oscillating buzzer without checking its circuit.

## 5. Software Control

Your buzzer has an internal oscillator operating at approximately 2700 Hz.

Therefore, you do not need ESP32 PWM to generate the audio frequency.

You only need GPIO HIGH and LOW.

```cpp
#define BUZZER_PIN 4

void setup() {
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);
}

void loop() {
    // Turn buzzer ON
    digitalWrite(BUZZER_PIN, HIGH);
    delay(500);

    // Turn buzzer OFF
    digitalWrite(BUZZER_PIN, LOW);
    delay(500);
}
```

### Can We Change the Buzzer Frequency?

Normally, **no**.

Your buzzer’s internal oscillator determines its frequency:

$f = 2700 \pm 200\text{ Hz}$

You can control:

- Beep duration
- Beep interval
- Number of beeps
- Repetition patterns

You cannot normally use ESP32 PWM to change its internal pitch.

For your ESP32-S3 Arduino IDE 3.3.x environment, the standard GPIO functions are sufficient:

| Arduino API | Purpose |
|---|---|
| `pinMode()` | Configure output |
| `digitalWrite()` | Switch buzzer ON/OFF |
| `digitalRead()` | Read GPIO |
| `delay()` | Blocking timing |
| `millis()` | Non-blocking timing |

No additional buzzer library is necessary.

## 6. Meaning of “REMOVE AFTER WASHING”

Your mechanical drawing explicitly identifies the sticker as a **masking label**.

Its purpose is to cover the sound outlet during PCB manufacturing and washing.

The sequence is:

1. Buzzer is soldered onto the PCB.
2. PCB undergoes cleaning after soldering.
3. The masking label protects the sound outlet from cleaning liquid and contaminants.
4. After washing and drying, the label is removed.
5. The sound outlet is exposed for normal operation.

For your breadboard experiments, remove the sticker before testing the buzzer.

## 7. One Mechanical Detail Worth Checking

There is a small inconsistency in the manufacturer’s specification:

- Specification table: pin spacing = 5.5 mm
- Mechanical drawing: the distance between the two pin centres appears to be 5.0 ± 0.2 mm

The drawing also indicates approximately 9 mm body diameter and 5.5 mm body height.

I recommend measuring the actual pin spacing before designing a custom PCB footprint.

## 8. Recommended ESP32 Learning Lab Teaching Objectives

I would use this particular buzzer to teach the following concepts:

| Lesson | Learning concept |
|---:|---|
| 1 | Active versus passive buzzer |
| 2 | Electromagnetic induction and magnetic force |
| 3 | Electromagnetic actuator and diaphragm vibration |
| 4 | Internal oscillator |
| 5 | GPIO output and digital switching |
| 6 | NPN transistor as an electronic switch |
| 7 | Inductive loads and switching transients |
| 8 | Blocking versus non-blocking timing using `millis()` |
| 9 | Buzzer integration with FreeRTOS tasks |

**My key recommendation:** Use this TMB09A05 as your example of an active electromagnetic buzzer, and use your previously discussed passive buzzer as the comparison.

This gives students an opportunity to understand three important concepts:

- Electromagnetic versus piezoelectric transduction
- Internal oscillator versus externally generated PWM
- Direct logic control versus transistor-based load switching

These are useful foundations for understanding how microcontrollers interface with real-world actuators.
