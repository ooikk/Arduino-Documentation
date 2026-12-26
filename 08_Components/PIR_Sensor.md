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

# Reference

https://lastminuteengineers.com/pir-sensor-arduino-tutorial/
