# HC-SR501 PIR (Passive Infrared) motion sensor - HW-416A

That explains the behaviour! The problem was most likely the inadequate supply voltage from the ESP32-S3 5V pin, rather than a defective HW-416A.

At only 2.4V, the PIR module's internal regulator and signal-processing circuit may not operate correctly.

Now that you have a proper 5V supply, the sensor responds, and you have found that the sensitivity and timer need adjustment.

## Recommended HW-416A configuration

| Setting | Recommended adjustment | Effect |
|---|---|---|
| Supply | Stable 5V | Reliable operation |
| Sensitivity (Sx) | Start at minimum, increase gradually | Adjusts detection distance |
| Delay (Tx) | Start at minimum | Shorter output HIGH duration |
| Stabilization | Allow 60 seconds | Allows sensor to settle |

## Understanding the two potentiometers

[Interfacing HC-SR501 PIR Motion Sensor with Arduino - Electronics 360](https://www.electronics360.org/interfacing-hc-sr501-pir-motion-sensor-with-arduino/)

- **Sensitivity:** Controls how much infrared change is needed to trigger detection. Higher sensitivity generally increases detection range.
- **Time delay:** Controls how long OUT remains HIGH after detection.

One important detail: the minimum timer setting does not necessarily mean instantaneous LOW after movement stops. The module may retrigger depending on its jumper configuration.

## One important lesson for your ESP32-S3 lab

The ESP32-S3 DevKit's 5V pin is generally connected to the USB/VIN power path; it is not a guaranteed 5V power source under every operating condition.

For external sensors, always verify the voltage under load.

For your PIR experiment, I recommend:

1. Use a regulated external 5V supply.
2. Connect ESP32 GND and PIR GND together.
3. Connect PIR OUT to an ESP32 GPIO.
4. Verify OUT is no higher than 3.3V before connecting it directly.

**Useful teaching point:** A sensor can have perfectly correct software and still behave incorrectly because its supply voltage is outside its specified operating range.


---

That explains the behaviour! The problem was most likely the inadequate supply voltage from the ESP32-S3 5V pin, rather than a defective HW-416A.

At only 2.4V, the PIR module's internal regulator and signal-processing circuit may not operate correctly.

Now that you have a proper 5V supply, the sensor responds, and you have found that the sensitivity and timer need adjustment.

## Recommended HW-416A configuration

| Setting | Recommended adjustment | Effect |
|---|---|---|
| Supply | Stable 5V | Reliable operation |
| Sensitivity (Sx) | Start at minimum, increase gradually | Adjusts detection distance |
| Delay (Tx) | Start at minimum | Shorter output HIGH duration |
| Stabilization | Allow 60 seconds | Allows sensor to settle |

## Understanding the two potentiometers


<img width="760" height="519" alt="image" src="https://github.com/user-attachments/assets/252cc69d-0766-48bd-99fb-7bd042a8fd7f" />

[electronics360.org](https://www.electronics360.org/interfacing-hc-sr501-pir-motion-sensor-with-arduino/)

- **Sensitivity:** Controls how much infrared change is needed to trigger detection. Higher sensitivity generally increases detection range.
- **Time delay:** Controls how long OUT remains HIGH after detection.

One important detail: the minimum timer setting does not necessarily mean instantaneous LOW after movement stops. The module may retrigger depending on its jumper configuration.

## One important lesson for your ESP32-S3 lab

The ESP32-S3 DevKit's 5V pin is generally connected to the USB/VIN power path; it is not a guaranteed 5V power source under every operating condition.

For external sensors, always verify the voltage under load.

For your PIR experiment, I recommend:

1. Use a regulated external 5V supply.
2. Connect ESP32 GND and PIR GND together.
3. Connect PIR OUT to an ESP32 GPIO.
4. Verify OUT is no higher than 3.3V before connecting it directly.

**Useful teaching point:** A sensor can have perfectly correct software and still behave incorrectly because its supply voltage is outside its specified operating range.

---

On your HW-416A PIR sensor, Single Trigger and Repeat Trigger determine how the OUT signal behaves when motion is detected while the output is already HIGH.

These modes are also called Non-retriggering (L mode) and Retriggering (H mode) on many HC-SR501-compatible modules.

## 1. Single Trigger (L mode)

Once motion is detected, OUT becomes HIGH and remains HIGH for the duration set by the timer.

Further movement during this period does not restart the timer.

<img width="1920" height="1080" alt="image" src="https://github.com/user-attachments/assets/67713dd5-4e61-4c19-8180-4a5b385927b7" />


[pietropoluzzi.it](https://pietropoluzzi.it/blog/embedded/arduino/fundamentals/input/hc-sr-501-pir-sensor/)

**Example: Timer = 5 seconds.**

| Time | Motion | OUT |
|---|---|---|
| 0s | Detected | HIGH |
| 2s | Detected again | HIGH |
| 5s | No new trigger | LOW |

The output returns LOW after the original 5-second period.

## 2. Repeat Trigger (H mode)

Once motion is detected, OUT becomes HIGH.

If further motion is detected while OUT is HIGH, the timer restarts.

<img width="627" height="391" alt="image" src="https://github.com/user-attachments/assets/40110d35-52ec-413c-8615-a8fcae155360" />


[instructables.com](https://www.instructables.com/Motion-Detector-Alarm-Circuit-Using-PIR-Sensor/)

**Example: Timer = 5 seconds.**

| Time | Motion | OUT |
|---|---|---|
| 0s | Detected | HIGH |
| 2s | Detected again | HIGH, timer restarted |
| 5s | No new trigger | HIGH |
| 7s | No new trigger | LOW |

The output remains HIGH until 5 seconds have elapsed without another trigger.

## 3. Comparison

| Feature | Single (L) | Repeat (H) |
|---|---|---|
| First detection | HIGH | HIGH |
| Further motion during HIGH | Ignored | Restarts timer |
| Timer | Fixed from initial trigger | Restarts on retrigger |
| Suitable for | One-shot event detection | Continuous occupancy detection |

## 4. Which mode should you use with ESP32-S3?

I recommend Repeat Trigger (H mode) for most motion-detection applications.

For example:

- **Automatic lighting:** Keep the light ON while movement continues.
- **Intruder detection:** Keep the alarm active while movement continues.
- **Automatic room occupancy:** Maintain an occupied state while motion is detected.

Single Trigger is useful when you want each detection event to generate a fixed-duration pulse, regardless of subsequent movement.

**Important:** A PIR sensor does not detect stationary people. Even in Repeat mode, if someone remains completely still, the sensor may stop detecting motion and OUT will eventually return LOW.

For your ESP32 learning lab, I suggest demonstrating both modes with a 5-second timer. It makes the difference very easy to observe using Serial Monitor.

---

No. **Not all PIR sensors require 5V or above.** Their operating voltage depends on the PIR sensor design and whether the module includes voltage-regulation and signal-processing circuitry.

There are two important categories.

## **1. PIR sensor modules**

These are complete modules containing a pyroelectric sensing element, amplifier, signal-processing IC and supporting circuitry.




**HC-SR501 / HW-416A**

Sensoren | AZ Delivery

<img width="30%" height="auto" alt="image" src="https://github.com/user-attachments/assets/5d7f229b-fe22-49b2-a5e0-c65ee65364d1" />

- Typical supply: 4.5–20V (verify the particular board).
- Usually has an onboard 3.3V regulator.
- Digital HIGH/LOW output.
- Not intended for direct 3.3V supply in its standard configuration.


**AM312 mini PIR**

AM312 Mini PIR Motion Sensor - Digital Output – Voltaat

<img width="30%" height="auto" alt="image" src="https://github.com/user-attachments/assets/9d086f86-f239-4582-af7a-a1b035fcfd49" />



- Typical supply: 2.7–12V.
- Designed for low-voltage operation.
- Digital output.
- Can generally operate directly from 3.3V.




**AS312 mini PIR**

AS312 (AM312) Mini PIR module - ขาย Arduino อุปกรณ์ฯ ,ESR meter 18650 : Inspired by LnwShop.com (v2)

<img width="30%" height="auto" alt="image" src="https://github.com/user-attachments/assets/64dc0f02-f652-42f5-90b3-856153ac1401" />

- Typically designed for low-voltage operation.
- Often operates from approximately 2.7–3.3V, depending on module implementation.
- Suitable for battery-powered applications.

## **2. Bare PIR sensing elements**


<img width="60%" height="auto" alt="image" src="https://github.com/user-attachments/assets/40faad10-a57f-4832-b58c-e899fad0a4ed" />


[szhaiwang.en.made-in-china.com](https://szhaiwang.en.made-in-china.com/product/IBwnrGxTsjcA/China-Lhi-778-Dual-Elements-PIR-Pyroelectric-Infrared-Detector.html?)


A bare PIR element is different from a complete PIR module.

It typically produces a very small electrical signal when it detects changes in infrared radiation.

It requires external circuitry:

- Biasing network.
- High-impedance amplifier.
- Signal filtering.
- Comparator or signal-processing circuit.

It does not simply connect to 5V and produce a digital output.

## **3. Comparison for ESP32-S3 applications**

| PIR type | Typical supply | 3.3V compatible? |
| --- | --- | --- |
| HC-SR501 | 4.5–20V | Generally no |
| HW-416A | Check board specification; commonly 4.5–20V | Generally no |
| AM312 | 2.7–12V | Yes |
| AS312 | Depends on module version | Usually yes within its specified range |
| Bare PIR element | Depends on external circuit | Requires interface circuit |

*These are typical specifications, not universal guarantees. Check the actual module datasheet.*

## **4. Important consideration: Supply voltage versus output voltage**

Do not confuse these two specifications.

For example, an HC-SR501 may require 5V at VCC but generate a 3.3V digital output.

ESP32 PIR Motion Sensor: Detect Movement with the HC-SR501
<img width="60%" height="auto" alt="image" src="https://github.com/user-attachments/assets/9ddb16f8-c5d2-4371-aa5c-36f82a538bdc" />


[coolplaydev.com](https://coolplaydev.com/esp32-pir-motion-sensor)

For your ESP32-S3:

- PIR VCC: 5V.
- PIR GND: ESP32 GND.
- PIR OUT: ESP32 GPIO, provided OUT is verified to be 3.3V or lower.

**My recommendation for your ESP32 learning lab:** Introduce both HC-SR501 and AM312. They make an excellent teaching comparison: one requires a higher supply voltage, while the other is designed for low-voltage embedded applications.


---

# Reference

https://lastminuteengineers.com/pir-sensor-arduino-tutorial/
