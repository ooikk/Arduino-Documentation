# Arduino IDE Setup: ESP32 and ESP8266

Student setup guide for ESP32 and ESP8266 (NodeMCU) boards.

<img width="60%" height="auto" alt="image" src="https://github.com/user-attachments/assets/f01b76da-5683-4346-bcde-fa049fed8682" />
<img width="60%" height="auto" alt="image" src="https://github.com/user-attachments/assets/09c19430-d2fb-44fc-a6da-bb550e2d6ae2" />




## 1. Install Arduino IDE

- [ ] Download the latest Arduino IDE: https://www.arduino.cc/en/software/
- [ ] Install it for your operating system (Windows / macOS / Linux).
- [ ] Open Arduino IDE once to confirm it starts.

## 2. Add Boards Manager URLs

1. Open **File > Preferences** (macOS: **Arduino IDE > Settings**).
2. Find **Additional Boards Manager URLs** under Settings.
3. Add both URLs below, one per line (click the icon at the right of the field to open the multi-line editor):

```text
https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
https://arduino.esp8266.com/stable/package_esp8266com_index.json
```

4. Click **OK**.

## 3. Install the board packages

1. Click the **Boards Manager** icon on the left-hand side of the IDE.
2. Search `esp32` and install **esp32 by Espressif Systems**.
   - Project page: https://github.com/espressif/arduino-esp32
3. Search `esp8266` and install **esp8266 by ESP8266 Community**.
4. Wait for both downloads to finish before continuing.

- [ ] esp32 package installed
- [ ] esp8266 package installed

## 4. Select your board

### ESP32

- **Tools > Board > esp32 > ESP32 Dev Module**

### ESP8266

- **Tools > Board > esp8266 > NodeMCU 1.0 (ESP-12E Module)**

> Always re-check the board selection when you switch between ESP32 and ESP8266. The wrong board selection is a common cause of upload failure.

## 5. ESP32 Tools settings

With **ESP32 Dev Module** selected, configure in the **Tools** menu:

| Setting | Value |
|---|---|
| Flash Mode | QIO 80MHz |
| Flash Size | 4MB (32Mb) |
| Partition Scheme | Default 4MB with spiffs |
| Upload Speed | 921600 (use 115200 if uploads fail) |
| Core Debug Level | None |

Leave the other settings at their defaults unless instructed otherwise.

## 6. ESP8266 Tools settings

With **NodeMCU 1.0 (ESP-12E Module)** selected, configure in the **Tools** menu:

| Setting | Value |
|---|---|
| Flash Size | 4MB (FS:2MB OTA:~1019KB) |
| CPU Frequency | 80 MHz |
| Upload Speed | 115200 (use 921600 only if uploads are reliable) |

Leave the other settings at their defaults unless instructed otherwise.

## 7. Connect the board and select the port

1. Connect the board to your computer with a **data** USB cable (some cables are charge-only and will not work).
2. Go to **Tools > Port** and select the COM port for your board (Windows: e.g. `COM5`; macOS: e.g. `/dev/cu.usbserial-...` or `/dev/cu.SLAB_USBtoUART`).
3. If you are not sure which port it is, unplug the board, note the ports listed, plug it back in, and pick the new one.

- [ ] Board connected
- [ ] Correct port selected

## 8. USB drivers (if the port does not appear)

Identify the USB-to-serial chip on your board and install its driver:

- **CH343P**: download `CH343SER.EXE` from
  https://www.wch-ic.com/downloads/CH343SER_EXE.html
- **CP2102** (used by many ESP32 boards): download the **CP210x Universal Windows Driver** from
  https://www.silabs.com/software-and-tools/usb-to-uart-bridge-vcp-drivers?tab=downloads

After installing the driver, unplug and reconnect the board, then check **Tools > Port** again.

## 9. Test: serial port print

Upload this test sketch (**Sketch > Upload**, or the right-arrow button):

```cpp
// Serial port test. Plain ASCII only in code and comments.
void setup() {
  Serial.begin(115200);
  Serial.println("Board started");
}

void loop() {
  Serial.println("Hello from board");
  delay(1000);
}
```

- [ ] Upload finishes with "Done uploading"
- [ ] **Tools > Serial Monitor** shows `Board started`, then `Hello from board` every second, at **115200 baud**

Notes:

- Serial Monitor / Serial Plotter baud rate must match `Serial.begin(...)` in the code. We use **115200**.
- Use **plain ASCII only** in code and comments. Special characters such as en-dash, degree sign or multiplication sign cause compile errors (for example `stray '\342'`). Write `0-1023`, `degC`, `x`.

## 10. Troubleshooting

### Port does not show up

1. Try another USB cable (must be a data cable) and another USB port.
2. Install the correct driver (Section 8): CH343P or CP2102.
3. On Windows, check **Device Manager > Ports (COM & LPT)**. A yellow warning icon means the driver is missing or wrong.
4. Restart Arduino IDE after installing drivers or board packages.

### Upload fails / "Failed to connect"

1. Confirm **Tools > Board** matches your actual board, and **Tools > Port** is correct.
2. Close Serial Monitor / Serial Plotter, then upload again (only one program can use the port).
3. **BOOT button method (ESP32):** hold **BOOT**, press and release **RESET** (or EN), release **BOOT**, then click Upload. Press **RESET** again after uploading to run the sketch.
4. Lower the upload speed to 115200 if uploads fail partway.

### Serial Monitor shows garbage characters

- Set the baud rate at the bottom right of Serial Monitor to **115200**, matching `Serial.begin(115200)`.

### Nothing prints in Serial Plotter

- Open **Tools > Serial Plotter** (not Serial Monitor), set baud to **115200**, and print numbers or `label:value` pairs only, for example `Temperature:24.95`. Units and extra text will not plot.

### Compile error with strange characters

- Remove non-ASCII characters from code and comments (en-dash, degree sign, curly quotes). Retype the line with plain keyboard characters.

## Quick checklist

- [ ] Arduino IDE installed
- [ ] Both Boards Manager URLs added
- [ ] esp32 and esp8266 packages installed
- [ ] Correct board selected (ESP32 Dev Module / NodeMCU 1.0)
- [ ] Tools settings configured for the board
- [ ] USB driver installed if needed (CH343P / CP2102)
- [ ] Correct port selected
- [ ] Serial print test uploaded and running at 115200 baud
