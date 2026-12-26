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
