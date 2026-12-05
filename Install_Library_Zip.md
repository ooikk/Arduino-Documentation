# Install Library Downloaded zip

You can install Library directly from official GitHub repository. This avoids relying on the Library Manager search.

Example below to install Arduino Audio Tools by Phil Schatzman: [arduino-audio-tools](https://github.com/pschatzmann/arduino-audio-tools)

In the official repository, its README recommends installing it from GitHub using a ZIP file or Git.

## Recommended: Install using ZIP

<img width="50%" height="auto" alt="image" src="https://github.com/user-attachments/assets/0c64da62-f284-47be-b1f5-d31d005fe92c" />


### Arduino Audio Tools

[Official GitHub repository](https://github.com/pschatzmann/arduino-audio-tools)

1. Open the [official repository](https://github.com/pschatzmann/arduino-audio-tools).
2. Click the green **Code** button.
3. Select **Download ZIP**.
4. Open Arduino IDE 2.3.x.
5. Select **Sketch → Include Library → Add .ZIP Library...**
6. Select the downloaded ZIP file.
7. Restart Arduino IDE.

<img width="70%" height="auto" alt="image" src="https://github.com/user-attachments/assets/ba904718-d256-47d1-aac1-7fd060a9ffa1" />

## Alternative: Install using Git on Windows

If you have Git installed, open PowerShell:

```powershell
cd "$HOME\Documents\Arduino\libraries"

git clone https://github.com/pschatzmann/arduino-audio-tools.git
```

Restart Arduino IDE afterwards.

## Verify installation

Open:

```text
File → Examples → Audio Tools
```

Or create a sketch and try:

```cpp
#include "AudioTools.h"

void setup() {
  Serial.begin(115200);
  Serial.println("Arduino Audio Tools installed");
}

void loop() {
}
```

If the header is recognized, the library is installed.

One correction to my earlier guidance: Arduino Audio Tools is not guaranteed to appear in Library Manager. The author's documented installation method is ZIP or Git. 

# Reference

[Install libraries in the Arduino IDE](https://support.arduino.cc/hc/en-us/articles/5145457742236-Install-libraries-in-the-Arduino-IDE)
