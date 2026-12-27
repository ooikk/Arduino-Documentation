# PIR Motion Sensor

This documentation covers the operating principles, internal construction, physics, module variations, electrical interfacing, adjustment procedures, PCB layout, and ESP32-S3 programming of Passive Infrared (PIR) motion sensors.

The practical examples use the **HC-SR501 / HW-416A module** as the primary reference, with the AM312 and other low-voltage PIR modules included for comparison.

The guide also incorporates our earlier troubleshooting observations:

- The standard HC-SR501 / HW-416A module with the large Fresnel lens is typically specified for 4.5V and above.
- Supplying 3.3V directly may cause unreliable operation.
- A stable external 5V supply resolved the sensor's failure to respond.
- Sensitivity and timer adjustments are necessary to obtain the desired response.
- Single-trigger and repeat-trigger modes behave differently.
- The ESP32-S3 5V header measured only 2.4V in our earlier test, even without a load. This is abnormal and must be investigated separately.

# 1. Introduction to PIR sensors

How to Use HC-SR501 PIR motion sensor: Pinouts, Specs, and Examples | Cirkit Designer

<img width="30%" alt="image" src="https://github.com/user-attachments/assets/8e66c64e-d793-42d2-aa59-78c24ec72cbd" />

TruSens HC-SR501 PIR Motion Detector | Rapid Electronics

<img width="30%" alt="image" src="https://github.com/user-attachments/assets/64caaaec-9b42-430a-94d0-8a2713d91860" />


AM312 Mini PIR Motion Sensor - Myduino

<img width="30%" alt="image" src="https://github.com/user-attachments/assets/9a298e46-56bc-46dd-8e39-6cede6c30688" />


Bewegungsmelder, PIR-Sensor - HC-SR501 – HSHL Mechatronik

<img width="30%" alt="image" src="https://github.com/user-attachments/assets/f2d5d9c9-0992-4518-8b90-dce21f046246" />

| How to Use HC-SR501 PIR motion sensor: Pinouts, Specs, and Examples \| Cirkit Designer | TruSens HC-SR501 PIR Motion Detector \| Rapid Electronics | AM312 Mini PIR Motion Sensor - Myduino | Bewegungsmelder, PIR-Sensor - HC-SR501 – HSHL Mechatronik |



|---|---|---|---|
| <img width="100%" alt="image" src="https://github.com/user-attachments/assets/8e66c64e-d793-42d2-aa59-78c24ec72cbd" /> | <img width="100%" alt="image" src="https://github.com/user-attachments/assets/64caaaec-9b42-430a-94d0-8a2713d91860" /> | <img width="100%" alt="image" src="https://github.com/user-attachments/assets/9a298e46-56bc-46dd-8e39-6cede6c30688" /> | <img width="100%" alt="image" src="https://github.com/user-attachments/assets/f2d5d9c9-0992-4518-8b90-dce21f046246" /> |



PIR stands for **Passive Infrared**.

A PIR sensor detects changes in infrared radiation emitted naturally by objects, particularly warm objects such as humans and animals.

Unlike ultrasonic or microwave sensors, a PIR sensor does not transmit an energy signal to detect objects.

It is passive because it only receives infrared radiation from its surroundings.

### 1.1 What does a PIR sensor actually detect?

All objects with a temperature above absolute zero emit electromagnetic radiation.

Human bodies, typically around 37°C internally, emit thermal infrared radiation.

When a person moves across the detection area, the infrared radiation reaching different portions of the sensor changes.

The PIR electronics detect this change and generate a digital output.

**Important distinction:** A PIR sensor detects changes in infrared radiation, not the presence of a person directly.

Consequently:

- A moving person can trigger the sensor.
- A stationary person may eventually become undetectable.
- A person moving across the detection zones is generally easier to detect than someone moving directly towards the sensor.
- Glass windows generally block much of the long-wave infrared radiation used by conventional PIR sensors.

# 2. Basic physics behind PIR detection

## 2.1 Infrared radiation

Infrared radiation is electromagnetic radiation with wavelengths longer than visible red light.

The thermal radiation emitted by objects can be described using Planck's radiation law.

For a blackbody, the spectral radiance is:

$B_{\lambda}(T)= \frac{2hc^2}{\lambda^5} \frac{1}{e^{hc/(\lambda kT)}-1}$

Where:

- $h$ = Planck's constant
- $c$ = Speed of light
- $k$ = Boltzmann constant
- $T$ = Absolute temperature
- $\lambda$ = Wavelength

The peak wavelength of thermal radiation can be approximated using Wien's displacement law:

$\lambda_{\max}=\frac{2898}{T}$

Where wavelength is measured in micrometres when temperature is in kelvin.

For a human body surface temperature of approximately 306K:

$\lambda_{\max}=\frac{2898}{306}$

$\boxed{\lambda_{\max}\approx9.47\ \mu m}$

This explains why PIR sensors commonly use pyroelectric elements sensitive to infrared wavelengths around 8–14 µm.

## 2.2 The pyroelectric effect

![Motion Detection Sensors and Circuits | Tutorials on Electronics | Next Electronics](https://images.openai.com/static-rsc-4/1zpeD5eaATusgNIXbZM9DWCW7CV_yo1P2pZWl_EG-kd7VcGs2q0a3_qWh2oF_Dy-DgygYx5O9kHj3lL321X5m8yx4eT5fZay3he8I7_Ja91-36bRWI1hsXOOxVqCePPQSEJReSa8aFM8DtpJf-gAgyw2gHKmA-tFiPnWd0nmcpI?purpose=inline)

[next.gr](https://www.next.gr/tutorials/sensors-and-transducers/motion-detection-sensors-and-circuits-tutorial?utm_source=chatgpt.com)

The heart of a PIR sensor is a pyroelectric material.

Common materials include:

- Lithium tantalate (LiTaO₃)
- Lithium niobate (LiNbO₃)
- PZT-based pyroelectric ceramics

These materials generate an electrical charge when their temperature changes.

The relationship can be simplified as:

$I_p=pA\frac{dT}{dt}$

Where:

- $I_p$ = Generated pyroelectric current
- $p$ = Pyroelectric coefficient
- $A$ = Active electrode area
- $dT/dt$ = Rate of temperature change

Notice that the output depends on the rate of temperature change, not simply the absolute temperature.

This is why a stationary person does not continuously generate a strong PIR signal.

## 2.3 Why are there two sensing elements?

Most conventional PIR sensors use two sensing elements connected in opposite polarity.

![What is a PIR Sensor, How it Works](https://images.openai.com/static-rsc-4/1q0JG8S8yBr7uZBASvK5yjYwE84pGzfrADhFLieHQV65GaZf0mEeYamLVJinng7g96leESQvgEPrdi4HSbxNbuNDvXsGOaC9KxASjPQ0GnTqUoHOEP3eYh__h_61QcaZT3wDZylDcr32ZypeINK6vkhCY-XeovhktQ57fzT8GQU?purpose=inline)

[thecustomizewindows.com](https://thecustomizewindows.com/2024/03/what-is-a-pir-sensor-works/?utm_source=chatgpt.com)

The two elements form a differential sensing arrangement.

When both elements receive approximately the same infrared radiation, their electrical outputs largely cancel.

When a warm object moves across the detection zones, one element receives more infrared energy than the other.

This produces a differential signal.

$V_{\text{PIR}}=V_1-V_2$

The differential arrangement helps reject common environmental disturbances, such as gradual temperature changes affecting both elements similarly.

It also explains why movement across the sensor's field of view is generally more effective than movement directly towards it.

# 3. Construction of a PIR sensor module

A typical HC-SR501 / HW-416A module contains several functional sections.

![HC-SR501 PIR Sensor: Features, Trigger Modes, and Uses](https://images.openai.com/static-rsc-4/z-ibm6viBzR19nyUQM1T9CzPYqfDMOcnpjoZ_cdWZmxCLYTZKHDRQU620cbSlO7OctXjCTk0e6TDDRktFPBjiE1LpUfcudrzjivUe13kxPEEdGWX-k3D7fyRzzRJIc5RtTmYsYODWKtSLFrePPgbFeurngBGCwqkcMvQ5aAoW5E?purpose=inline)

[allelcoelec.com](https://www.allelcoelec.com/blog/HC-SR501-PIR-Sensor-Features%2CTrigger-Modes%2Cand-Uses.html?utm_source=chatgpt.com)

## 3.1 Main components

| Component | Function |
| --- | --- |
| Fresnel lens | Collects and focuses infrared radiation |
| Pyroelectric element | Converts temperature changes into electrical signals |
| BISS0001 IC | Amplifies and processes the PIR signal |
| Voltage regulator | Provides regulated internal supply |
| Sensitivity potentiometer | Adjusts detection sensitivity |
| Timer potentiometer | Adjusts output duration |
| Trigger jumper | Selects single or repeat triggering |
| Output circuitry | Produces digital HIGH/LOW signal |

## 3.2 Fresnel lens

![φ16.8mm Round Infrared Fresnel Lens | Focal Length 19mm | 20M Sensing for PIR Probe Night Light - Shandong Yuying Optical Instrument Co., Ltd](https://images.openai.com/static-rsc-4/JEN8PEbgeqZnHKTrPSqe8P7HtnqBq9IJvhqgoKpzpflZ5h5eOZyOX5J2wpajyDU5hW-5TT93h7hsBZ1C2i8LvhUqoKLMv_Zg--edukiUmlqZVm5351OhfAJqIjk1-OroSnceZBnnGHg8JhHrpXBzA6IySmgQQY4TjIv6XIwfGSw?purpose=inline)

[yuyingfresnel.com](https://www.yuyingfresnel.com/InfraredSensingFresnelLens/Infrared-Fresnel-Lens-1719.html?utm_source=chatgpt.com)

The white plastic dome is not merely a protective cover.

It is a Fresnel lens containing multiple optical segments.

Each segment focuses infrared radiation from a particular direction onto the pyroelectric sensing element.

The segments divide the detection area into alternating detection zones.

When a person moves through these zones, the infrared energy reaching the two sensing elements changes.

The Fresnel lens therefore:

1. Increases the effective detection distance.
2. Creates multiple detection zones.
3. Determines the field of view.
4. Helps concentrate infrared energy onto the sensing element.

Removing or incorrectly positioning the lens can significantly reduce detection performance.

## 3.3 BISS0001 signal-processing IC

![motion_sensor_BISS0001](https://images.openai.com/static-rsc-4/W6WAjxkuU6A7Xqy8-hOg2VSwH9_2b6HjHsoVLdJnpuwoPdjtnIfIvSDDH0GnufaK0kHgjXiow59zijxgsgTIblFss7p61CSIkTRrIShSF_eGYB26tNGye60Xx9DVL_feB7UIkushzAzhyDegpoUF3Sd8ApRL4i4gzjFPk4RXYsM?purpose=inline)

[hatakekara.com](https://hatakekara.com/motion_sensor_biss0001/?utm_source=chatgpt.com)

The BISS0001 is a dedicated PIR motion detector controller.

It contains functional blocks including:

- High-impedance input amplification.
- Signal filtering.
- Voltage comparison.
- Timing circuitry.
- Trigger control.
- Output control.

The PIR element produces a very small signal. It cannot directly drive an ESP32 GPIO.

The BISS0001 processes this signal and generates a digital output suitable for an external microcontroller.

The exact supporting circuitry and pin connections depend on the board implementation.

# 4. Types of PIR modules available

Different PIR modules are designed for different supply voltages, sizes, detection distances and applications.

![Sensor de Movimiento PIR en Modulo HC-SR501 con Lente Fresnel | Hi-Fi SAC Perú](https://images.openai.com/static-rsc-4/o37opf7fig3v8KIRf85nASeSmSjdXimd0yHXriOdVDHsqT1j2WZj8CYnkZcfwMcJb5svBoa67T6iN2WYz3IQYlFBVnZSkSZS9cfrUpuMpneTSKvXXvwhXBgw2gUPebjjOUHwdPD_DwNJjOa_7JG05wx4w_gf17jDn4g9vlvcBsc?purpose=inline)

![AM312 Mini PIR Motion Sensor - Digital Output – Voltaat](https://images.openai.com/static-rsc-4/MC0V4B5-gPEPrPdXnnE6gjxQXfus-vafiraxkS8GNVGjuTL1song6auOPFWhbZeU9Y0BylP-5J74gfr3rKKPfPuyQ9xqmMz9UPXch7kk018F67Xc6mxbRoNR2PfyONYqYAxOyD4JHbcEtyz3HJOAZ6AmKaXjKc7rojZxP1KOjTs?purpose=inline)

![2 PCS RE200B-P Human Infrared Pyroelectric Sensor 200BP 2.2V - 15V Radial Sensor | eBay](https://images.openai.com/static-rsc-4/rHSH3B8e3MZ-zLQmXnp5VsiRT-uyqzxXfwu7mfvNsApqt_iRUc_Lyu6ByFbya2xni_2SRRRaTIyvuhE0p1wykfE0WlDX14O9pTkTTSac8groamNue5gpQi5JfgDfu4GdxHsyiZefuQBvQkzsbVrl56as_as1SN9l1qrWRMT7E8Q?purpose=inline)

## 4.1 Module comparison

| Module | Typical supply | Characteristics |
| --- | --- | --- |
| HC-SR501 | 4.5–20V | Adjustable sensitivity and timer |
| HW-416A | Commonly 4.5–20V | HC-SR501-style module; verify variant |
| AM312 | 2.7–12V | Compact, low-voltage operation |
| AS312 | Variant-dependent | Compact PIR module |
| RE200B | Requires external circuit | Bare pyroelectric sensing element |

The specifications above are typical product specifications, not universal guarantees.

### HC-SR501 / HW-416A

![PIRモーションモジュール (HC-SR501) — SunFounder Universal Maker Sensor Kit  ドキュメント](https://images.openai.com/static-rsc-4/5SDpmGiSHiji0XeFQBxfM8z5bTa3aTXE4631g_XOj-w7UVd6eDHHCNCPPNc2RKKb9JA8y3v46uoKqmuHATvQn8TrMcuHxZwDsJq8U4HglCfmGv0hjWWwmQa_PuMHolAc-tt5Pjdc_W897YSMxLY7zlEDsRtYF8inQJumzt6gllE?purpose=inline)

[docs.sunfounder.com](https://docs.sunfounder.com/projects/umsk/ja/latest/01_components_basic/12-component_pir_motion.html?utm_source=chatgpt.com)

This is our primary experimental module.

Typical characteristics:

- Operating voltage: 4.5–20V DC.
- Recommended operating supply: 5V.
- Internal regulated supply: approximately 3.3V on common versions.
- Digital output.
- Adjustable detection sensitivity.
- Adjustable output delay.
- Selectable single/repeat trigger modes.

**Our practical finding:** Direct 3.3V supply resulted in abnormal behaviour. A proper 5V supply restored operation.

### AM312

![Tiny AM312 PIR Passive Infra Red Motion Detector — PMD Way](https://images.openai.com/static-rsc-4/Og8tt-39xsMMBY6PclL0HRrrYwZHR89jVt0l3VunsDw4qlnohyhbkEx3p_EEvSeiAM6NV1R6SJA6SLAX7sJZUab5MeC8KqH_syVufWyrtI5vSUPSai61x3Y-pU8Te62jVhE3kRRZmrY_gdCF7KtlanTPr4x9YmeQmZ_3aKg8SAw?purpose=inline)

[pmdway.com](https://pmdway.com/products/tiny-am312-pir-passive-infra-red-motion-detector?utm_source=chatgpt.com)

The AM312 is useful for low-power embedded systems.

Its small size and low-voltage operating range make it suitable for direct integration with 3.3V microcontrollers, provided the particular board's supply and output specifications are observed.

Unlike the HC-SR501, many AM312 modules do not provide user-adjustable sensitivity and timer potentiometers.

# 5. Hardware interface with ESP32-S3

## 5.1 Electrical characteristics

For the standard HC-SR501 / HW-416A, the following are useful design assumptions.

| Parameter | Typical value |
| --- | --- |
| VCC | 4.5–20V |
| Recommended supply | 5V |
| Internal logic supply | Approximately 3.3V |
| Output LOW | Approximately 0V |
| Output HIGH | Approximately 3.3V |
| Output type | Digital |
| Current consumption | Typically tens of µA to a few mA, depending on board version |

For current consumption, consult the specific module datasheet or measure the actual board. The presence of an onboard regulator and indicator LED can change the consumption.

## 5.2 Application circuit

![ESP32 MicroPython Motion Sensor | ESP32 MicroPython Tutorial](https://images.openai.com/static-rsc-4/kMbu7EPEVItpx_n_3ygRs_EWvdtD3XiM4TcM_X00fU6gHUcWHntpYzcv1h7jvSoq2p1-5D5Th1xyuIBqvqjS8IuYSHBnpRtAOWuu5SqryVPMajrKmsrfrFCEBJwABN1fIbbVdTSDqG27K90OxY0lxZuHEMr5HsNo8NMsj-igEeg?purpose=inline)

[newbiely.com](https://newbiely.com/tutorials/esp32-micropython/esp32-micropython-motion-sensor?utm_source=chatgpt.com)

The recommended connections are:

| HC-SR501 / HW-416A | ESP32-S3 |
| --- | --- |
| VCC | External regulated 5V |
| OUT | GPIO 15 |
| GND | GND |

The external supply and ESP32 must share a common ground.

### Circuit diagram

```plaintext
          Regulated 5V supply
                 |
                 |
             +---+---+
             |       |
          PIR VCC   ESP32 5V*
             |
       +-------------+
       | HC-SR501    |
       |             |
       |         OUT +-------- GPIO15
       |             |
       |         GND +----+--- ESP32 GND
       +-------------+    |
                          |
                     Supply GND
```

*The ESP32 5V header is shown for reference only. In our experiment it measured 2.4V even without a load, so do not rely on it until the fault is resolved. Use an independent regulated 5V supply.*

**Important electrical safety:** ESP32-S3 GPIOs are not 5V tolerant. Verify the PIR output voltage before connecting it directly. If OUT can reach 5V, use an appropriate voltage divider or logic-level interface.

## 5.3 Output current and driver requirements

The PIR module output is a logic signal, not a power output.

It is intended to communicate a detection state to a microcontroller.

Do not connect a motor, relay coil, lamp or other high-current load directly to the PIR output.

For a relay, use a transistor or MOSFET driver stage.

Example:

```plaintext
ESP32 GPIO
    |
    R
    |
    +------ Gate (logic-level MOSFET)
                   |
                MOSFET
                   |
                 GND

External supply ---- Relay coil ---- MOSFET drain
```

For a relay coil, add a flyback diode across the coil.

# 6. Tuning and calibration

![Configuring HC-SR501 PIR Motion Sensor Detection Range and Output Timing](https://images.openai.com/static-rsc-4/EH4-V25L_nbKtuW-B7gqSyXKrKGy_OVdGrK8SIBz9xlbAkGQrtZFs4SWlwkl7fQj30ZUfd3JBdEaiGEYjMaV9qAZTMpzVT-It93MVjS3p_fzM_DTXCjQ399ym9D7mEKAK4tyybInIXPgyOBbuEZ4nO1Jn9b6BAvG79Pl4IzISL4?purpose=inline)

[esp32.implrust.com](https://esp32.implrust.com/pir-sensor/settings.html?utm_source=chatgpt.com)

The HC-SR501 typically provides two potentiometers and one trigger-mode jumper.

## 6.1 Sensitivity adjustment

The sensitivity potentiometer controls the detection range.

- Clockwise generally increases sensitivity.
- Counterclockwise generally decreases sensitivity.

The precise direction should be confirmed on the specific board.

Increasing sensitivity generally increases the distance at which motion can be detected, but may also increase unwanted triggering.

Recommended calibration:

1. Start with low sensitivity.
2. Place the sensor at the intended installation location.
3. Walk across its detection zones.
4. Increase sensitivity gradually.
5. Repeat until the required detection range is achieved.

## 6.2 Timer adjustment

The timer controls how long OUT remains HIGH after a trigger.

- Minimum setting: Shorter output duration.
- Maximum setting: Longer output duration.

Typical HC-SR501 modules have a delay range of several seconds to several minutes, but the actual range depends on the module components.

## 6.3 Single trigger versus repeat trigger

![HC-SR501 PIR Sensor | Pit](https://images.openai.com/static-rsc-4/NSU2M4l3Egs59zQv9-1nh_sDhg9OwtA0TL9rI9QyyvU4UXru9dOFpaIVN2mh9KCZYMIQ9SQ2JsKbyNDqc1Gv323ucqsyYe4tCO3ks0H1isoHuV99PHdlnEjSy2p0fgrItOzf6qEOBmOJFowYdSP1banLawL5R3qZGCaI7I7NXAo?purpose=inline)

[pietropoluzzi.it](https://pietropoluzzi.it/blog/embedded/arduino/fundamentals/input/hc-sr-501-pir-sensor/?utm_source=chatgpt.com)

The jumper selects two operating modes.

**Single trigger (L mode / non-retriggering)**

Once motion is detected, OUT becomes HIGH.

Further movement during the HIGH period does not restart the timer.

Example with a 5-second timer:

| Time | Event | Output |
| --- | --- | --- |
| 0s | Motion detected | HIGH |
| 2s | Motion detected again | HIGH |
| 5s | Original timer expires | LOW |

**Repeat trigger (H mode / retriggering)**

Further movement while OUT is HIGH restarts the timer.

Example:

| Time | Event | Output |
| --- | --- | --- |
| 0s | Motion detected | HIGH |
| 2s | Motion detected again | HIGH, timer restarted |
| 5s | Timer not expired | HIGH |
| 7s | Timer expires | LOW |

### Which mode should you use?

| Application | Recommended mode |
| --- | --- |
| Automatic lighting | Repeat |
| Occupancy detection | Repeat |
| One-shot event notification | Single |
| Simple motion alarm | Either, depending on alarm logic |

Remember that a PIR detects movement, not continuous human presence. A stationary person may eventually stop triggering the sensor even in repeat mode.

## 6.4 Initial stabilization

After power-up, allow approximately 30–60 seconds or longer for stabilization.

During this period, the output may change unpredictably.

For repeatable experiments:

- Keep the sensor stationary.
- Avoid pointing it towards heaters or direct sunlight.
- Avoid airflow from air conditioners.
- Allow the sensor to stabilize before evaluating detection performance.

# 7. PIR sensor board layout

## 7.1 HC-SR501 / HW-416A board layout

![Motion-controlled Lamp (Without a Microcontroller) - Hackster.io](https://images.openai.com/static-rsc-4/JwmbhcxujhRpkwIEzsQooOO2jlEs6Kt_ujsO9IW4uVfyhYtircotYocnzGeE2pxm_0TM2QW_whJpvCpWWiNn4cgdBjYIQ5wiqtTCHWY5IBntqyBZvpadBJPhCnQss0-KOimemv1rvS40C-4TaOogoLPnEjMxXB_hfmGwODVVtXw?purpose=inline)

[hackster.io](https://www.hackster.io/Akshet_Patel/motion-controlled-lamp-without-a-microcontroller-cf472f?utm_source=chatgpt.com)

The typical board layout can be divided into four functional areas:

| Board area | Components | Purpose |
| --- | --- | --- |
| Optical section | Fresnel lens and PIR element | Infrared detection |
| Processing section | BISS0001 | Signal amplification and processing |
| Adjustment section | Two potentiometers and jumper | Sensitivity, delay and trigger mode |
| Interface section | VCC, OUT, GND | External electrical connection |

The actual component positions differ between HC-SR501 and HW-416A board revisions.

## 7.2 PCB design considerations

If designing your own PIR interface PCB, consider the following:

1. Keep the high-impedance PIR sensing input traces short.
2. Keep switching power supplies and high-current traces away from the sensing circuitry.
3. Provide adequate decoupling capacitors near the processing IC.
4. Use a stable regulated supply.
5. Avoid placing heat-generating components close to the PIR element.
6. Keep the Fresnel lens aligned with the sensing element.
7. Provide a common ground between the sensor and microcontroller.

The PIR sensing element is sensitive to electrical interference and thermal disturbances. PCB layout can therefore affect detection reliability.

# 8. ESP32-S3 programming

The ESP32-S3 can read the PIR output using an ordinary digital GPIO input.

No special PIR library is required for the HC-SR501 / HW-416A.

The Arduino `digitalRead()` function is sufficient.

## 8.1 Basic interface

![2.16 HR-SR501 | ELEGOO Wiki](https://images.openai.com/static-rsc-4/tvPNInHyPw1M3qnnxNJiN9QMnhwO_ObWgoOxr8Xiptjiz3ieyZ-WQqTy17fl4SgfcHbJMgrBojY6eTFzvdcmsq2P0O6qLR6vM7ypMYCkx1YjAP4-JDEnyO-Lfy_vuo3r-xocit56Gp10CWV6w0lJwlpNlx3joNUqYQDnG_FejJ8?purpose=inline)

[wiki.elegoo.com](https://wiki.elegoo.com/oshw-getting-started-kits/hcsr501?utm_source=chatgpt.com)

For this example:

| Signal | ESP32-S3 |
| --- | --- |
| PIR OUT | GPIO 15 |
| PIR GND | GND |
| PIR VCC | External 5V |

GPIO 15 is an example. Other suitable GPIOs can be used.

## 8.2 Sample sketch 1: Basic PIR detection

This sketch reads the PIR output and reports motion detection through Serial Monitor.

```cpp
/*
  Project: PIR Motion Detection
  Board: ESP32-S3
  Sensor: HC-SR501 / HW-416A

  Connections:
    PIR OUT -> GPIO 15
    PIR GND -> ESP32 GND
    PIR VCC -> External regulated 5V

  Ensure PIR OUT is <= 3.3V.
*/

const int PIR_PIN = 15;

int pirState = LOW;

void setup() {
  Serial.begin(115200);

  pinMode(PIR_PIN, INPUT);

  Serial.println();
  Serial.println("ESP32-S3 PIR Motion Detection");
  Serial.println("Allow sensor to stabilize...");
  
  delay(60000);

  Serial.println("PIR sensor ready.");
}

void loop() {

  int currentState = digitalRead(PIR_PIN);

  if (currentState == HIGH && pirState == LOW) {
    Serial.println("Motion detected!");
    pirState = HIGH;
  }

  else if (currentState == LOW && pirState == HIGH) {
    Serial.println("Motion stopped.");
    pirState = LOW;
  }

  delay(50);
}
```

### Expected Serial Monitor output

```plaintext
ESP32-S3 PIR Motion Detection
Allow sensor to stabilize...
PIR sensor ready.

Motion detected!
Motion stopped.
Motion detected!
Motion stopped.
```

The sketch detects changes in the output state rather than repeatedly printing while OUT remains HIGH.

## 8.3 Sample sketch 2: PIR with LED indication

This example adds an LED to indicate detected motion.

```cpp
/*
  ESP32-S3 + HC-SR501
  PIR motion detection with LED indication
*/

const int PIR_PIN = 15;
const int LED_PIN = 2;

void setup() {

  Serial.begin(115200);

  pinMode(PIR_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);

  digitalWrite(LED_PIN, LOW);

  Serial.println("Initializing PIR sensor...");
  delay(60000);

  Serial.println("Ready.");
}

void loop() {

  bool motionDetected = digitalRead(PIR_PIN);

  digitalWrite(LED_PIN, motionDetected);

  if (motionDetected) {
    Serial.println("Motion detected");
  }

  delay(200);
}
```

Note: GPIO 2 is an example LED output. If your particular DevKitC-1 revision does not have an onboard LED connected to GPIO 2, connect an external LED with a suitable current-limiting resistor.

## 8.4 Sample sketch 3: Non-blocking PIR event detection

For more advanced ESP32 applications, avoid using long delays in the main loop.

The following sketch uses `millis()` to maintain the sensor's initialization period and detect state transitions without blocking other tasks.

```cpp
/*
  ESP32-S3 PIR Motion Detection
  Non-blocking initialization and event detection
*/

const int PIR_PIN = 15;

const unsigned long WARMUP_TIME = 60000;

unsigned long startTime;

bool sensorReady = false;
bool lastState = LOW;

void setup() {

  Serial.begin(115200);

  pinMode(PIR_PIN, INPUT);

  startTime = millis();

  Serial.println("PIR initializing...");
}

void loop() {

  unsigned long currentTime = millis();

  // Wait for PIR stabilization
  if (!sensorReady) {

    if (currentTime - startTime >= WARMUP_TIME) {

      sensorReady = true;
      lastState = digitalRead(PIR_PIN);

      Serial.println("PIR sensor ready.");
    }

    return;
  }

  bool currentState = digitalRead(PIR_PIN);

  // Detect rising edge
  if (currentState == HIGH && lastState == LOW) {
    Serial.println("Motion detected!");
  }

  // Detect falling edge
  if (currentState == LOW && lastState == HIGH) {
    Serial.println("Motion stopped.");
  }

  lastState = currentState;
}
```

This version is a better foundation for future integration with FreeRTOS, Wi-Fi, MQTT and other ESP32 tasks.

# 9. Troubleshooting guide

Our experiments with the HW-416A identified an important issue: the power supply must be verified before investigating software.

| Symptom | Possible cause | Recommended action |
| --- | --- | --- |
| Always HIGH | Supply instability, initialization or wiring | Verify VCC, GND and OUT |
| Always LOW | Insufficient supply, incorrect wiring or sensor fault | Verify 5V supply and wait for stabilization |
| No response to movement | Low sensitivity or incorrect lens positioning | Increase sensitivity and inspect lens |
| Triggers randomly | Electrical interference, airflow or thermal changes | Improve sensor placement |
| Triggers too frequently | Excessive sensitivity | Reduce sensitivity |
| Output remains HIGH too long | Timer setting too high | Reduce timer |
| ESP32 reads incorrect state | Output voltage or grounding problem | Measure OUT and check common GND |

## 9.1 Our 2.4V power supply investigation

An important observation from our experiment:

Abnormal measurement

**ESP32-S3 5V header measured 2.4V even without a load.**

This is not normal.

The 5V header should normally provide approximately 5V when supplied through a functioning USB power path.

Recommended investigation:

1. Measure USB VBUS relative to GND.
2. Measure the 5V header relative to GND.
3. Measure the 3V3 header relative to GND.
4. Compare the readings.

| Measurement | Expected |
| --- | --- |
| USB VBUS | Approximately 5V |
| 5V header | Approximately 5V |
| 3V3 header | Approximately 3.3V |

If USB VBUS is 5V but the header reads 2.4V, investigate the board's power path, protection components and possible damage.

Do not use this header to power external peripherals until the problem is resolved.

## 9.2 Recommended diagnostic procedure

For an HW-416A that is not responding:

1. Use a known-good regulated 5V supply.
2. Connect common GND.
3. Allow 60–90 seconds for stabilization.
4. Set sensitivity to a moderate level.
5. Set timer to minimum.
6. Select repeat trigger mode.
7. Walk across the sensor's detection field.
8. Measure OUT with a multimeter.
9. Only after verifying the output, connect it to the ESP32-S3.

# 10. Applications of PIR sensors

![PIR Sensörlü ve Uygulama Kontrolü ile Akıllı Tavan Işığı-Çin'inPIR hareket Sensörü Anahtarı, Zigbee Kontrol Anahtarı](https://images.openai.com/static-rsc-4/OZFhHyfgK4XT_PBa3R5G7fkCxj7CanjK7uIpCYewWFem9rhv2jjuWlbWzBv9s0kDFsiWIWaWtFuI-lzFbDG7J-KUVAeBQuaWQOyjP2pB0ZJnPZCQXDMrQPWKmBCAbmzUdfRz-2dCsIqxqYQKCBGNbWH3UQJV1KY-AyI2TljsQaQ?purpose=inline)

![What is a Passive Infrared (PIR) Sensor? PIR Sensor Meaning | Isarsoft](https://images.openai.com/static-rsc-4/Y09DCwvAA5nUqkPEFDU1mgXc95q7GTKves-U97WPJeZ4dLubHjLImg7ypB7LuIH-G0Iu_2Z_42wmxEfOcxXMAD2zf_diILuhHs_XBOAmVRBqk-KKJvc2lBkze6Pf17ULeLfiCCqekASAG7h4OPykt1YQB44T-fDM1d2WAk6XfiQ?purpose=inline)

![Universal design principles: Low physical effort | Universal design, Design, Automatic door](https://images.openai.com/static-rsc-4/XDoyhsTj2hEXCgxjoc0QXobfDSYtaDmsD5H10t5KfmFnRNKpgQYlx3YRYmNwoNwxeM_ap2AG1tsuh5Bkg4cjucxYNLHnAcgIp-VRUSkMNPFJQc9RQg0lTdwCWd7TLFVt_OqTd7JqouF-RTlGrnXnvGJPdV_fw-Blt8BzyLGRzAc?purpose=inline)

Common applications include:

| Application | Function |
| --- | --- |
| Automatic lighting | Turn lights on when movement is detected |
| Security alarm | Detect movement in protected areas |
| Smart home | Trigger automation routines |
| Energy management | Control lighting and ventilation |
| Automatic doors | Provide motion-triggered input |
| IoT monitoring | Send occupancy-related events to cloud services |

PIR sensors are particularly useful for battery-powered IoT systems because they consume relatively little power.

However, they are not suitable as the only means of determining whether a room is occupied continuously.

# 11. Suggested practical experiments

For your ESP32-S3 learning lab, I recommend these exercises.

| Lab | Experiment | Learning objective |
| --- | --- | --- |
| 1 | Read PIR output using `digitalRead()` | Digital GPIO input |
| 2 | Compare single and repeat trigger | Understand retriggering |
| 3 | Adjust sensitivity | Understand detection range |
| 4 | Adjust timer | Understand output duration |
| 5 | Measure VCC and OUT | Understand electrical interface |
| 6 | Drive an LED using PIR | Digital output control |
| 7 | Control a relay using a MOSFET | Driver circuit design |
| 8 | Send motion events using Wi-Fi | IoT application |

# 12. Technical references

Useful documents to consult when developing the hardware and teaching materials:

1. BISS0001 PIR controller datasheet – internal architecture, timing and electrical characteristics.
2. HC-SR501 module documentation – typical supply voltage, adjustment and trigger modes.
3. ESP32-S3 datasheet – GPIO electrical limits and input characteristics.
4. Espressif ESP32-S3-DevKitC-1 User Guide – board power connections and USB interfaces.
5. AM312 module datasheet – low-voltage PIR implementation.

The exact electrical specifications of HW-416A should be verified against the actual board revision. The name HW-416A alone does not guarantee identical circuitry across manufacturers.

# 13. Key takeaways

1. PIR sensors detect changes in infrared radiation, not movement mechanically.
2. The pyroelectric effect converts changes in temperature into electrical signals.
3. The Fresnel lens creates multiple detection zones and increases detection range.
4. The BISS0001 processes the weak PIR signal and generates a digital output.
5. Standard HC-SR501 / HW-416A modules with the large lens typically require at least 4.5V; 5V is a practical supply.
6. AM312 is an alternative for 3.3V embedded applications.
7. Sensitivity, timer and trigger mode determine how the module responds to movement.
8. Always verify the output voltage before connecting it to an ESP32 GPIO.
9. A PIR sensor cannot reliably detect a stationary person.

The most important engineering lesson from our experiment is that **correct power supply, sensor characteristics and signal interfacing must be established before debugging the microcontroller software.**

---

# PIR Motion Sensor – ESP32-S3 Technical Guide

## 1. Operating principle

PIR means Passive Infrared. It detects changes in infrared radiation emitted by warm objects. A pyroelectric element converts changes in temperature into electrical charge.

$I_p = pA \frac{dT}{dt}$

Wien's law explains the infrared wavelength:

$\lambda_{\max} = \frac{2898}{T}$

At 306K, peak wavelength is approximately 9.47 µm.

## 2. Internal construction

Fresnel lens: focuses infrared radiation and creates detection zones.

Dual pyroelectric element: detects differential infrared changes.

BISS0001: amplifies and processes the signal.

Voltage regulator: provides internal regulated power.

Two potentiometers: adjust sensitivity and delay.

Jumper: selects single or repeat triggering.

## 3. Types of PIR modules

| Module | Typical supply |
|---|---|
| HC-SR501 | 4.5–20V |
| HW-416A | Commonly 4.5–20V |
| AM312 | 2.7–12V |
| AS312 | Version-dependent |
| Bare PIR element | Requires external circuit |

## 4. Hardware interface

HC-SR501 / HW-416A recommended connection:

| Sensor | ESP32-S3 |
|---|---|
| VCC | External regulated 5V |
| OUT | GPIO 15 |
| GND | Common GND |

Verify OUT is no higher than 3.3V before direct GPIO connection. Use a level-shifting circuit if necessary.

Do not drive a relay or motor directly from the PIR output. Use a transistor or MOSFET driver.

## 5. Tuning

Sensitivity: controls detection range.

Timer: controls output HIGH duration.

Single trigger (L): subsequent movement does not restart the timer.

Repeat trigger (H): subsequent movement restarts the timer.

Allow approximately 60 seconds for stabilization before testing.

## 6. PCB layout considerations

Keep PIR input traces short.

Keep switching circuits away from the sensing element.

Use proper decoupling.

Avoid heat sources and airflow near the sensor.

Align the Fresnel lens with the sensing element.

## 7. ESP32-S3 sample sketch

```cpp
const int PIR_PIN = 15;
int lastState = LOW;

void setup() {
  Serial.begin(115200);
  pinMode(PIR_PIN, INPUT);

  Serial.println("PIR initializing...");
  delay(60000);
  Serial.println("PIR ready.");
}

void loop() {
  int state = digitalRead(PIR_PIN);

  if (state == HIGH && lastState == LOW) {
    Serial.println("Motion detected!");
  }

  if (state == LOW && lastState == HIGH) {
    Serial.println("Motion stopped.");
  }

  lastState = state;
  delay(50);
}
```

## 8. Practical troubleshooting

Always HIGH: check supply, wiring and initialization.

Always LOW: check supply, sensor element and sensitivity.

Random triggering: check airflow, heat sources and interference.

Incorrect ESP32 readings: measure OUT and check common ground.

## 9. Practical power supply finding

In our HW-416A experiment, 3.3V supply caused abnormal operation. A proper 5V supply restored detection.

The ESP32-S3 5V header also measured 2.4V without load. This is abnormal and requires separate power-path investigation.

## 10. Applications

Automatic lighting, security alarms, smart homes, occupancy-related automation and IoT motion monitoring.

## 11. Learning exercises

Digital GPIO input.

Single versus repeat triggering.

Sensitivity adjustment.

Timer adjustment.

Voltage and current measurement.

LED and relay driver circuits.

Wi-Fi motion-event reporting.

Engineering caution: Specifications vary between module manufacturers and revisions. Verify the actual board before finalizing electrical connections.
