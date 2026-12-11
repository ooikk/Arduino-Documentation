# ESP32-S3 Internet Radio
## Technical Documentation

- **Platform:** ESP32-S3-WROOM-1-N16R8
- **Audio amplifier:** MAX98357A I²S Class-D amplifier
- **Station database:** Radio Browser API
- **Audio library:** ESP32-audioI2S by schreibfaul1
- **Development environment:** Arduino IDE

***

## 1. Project Overview

This project implements an Internet Radio using an ESP32-S3 microcontroller. It retrieves Internet radio station information from the Radio Browser API and streams audio over Wi-Fi to a speaker through a MAX98357A I²S audio amplifier.

The application provides the following functions:

- Retrieve countries from Radio Browser.
- Browse radio stations by country.
- Filter countries by continent.
- List radio stations with pagination.
- Search stations by station name, genre/tags, and language.
- Play Internet radio streams.
- Adjust audio volume.
- Pause and resume playback.
- Maintain a list of favourite stations.
- Store favourites persistently in ESP32 NVS.
- Recover Wi-Fi connectivity and reconnect to the previous stream.

The current user interface is operated through the Arduino Serial Monitor. A physical display and input interface are reserved for a future development stage.

### 1.1 Main Features

| Feature | Implementation |
|---|---|
| Station database | Radio Browser API |
| Network connection | Wi-Fi |
| API communication | HTTPS |
| Audio streaming | HTTP/HTTPS Internet radio streams |
| Audio decoder | ESP32-audioI2S |
| Audio output | I²S |
| Audio amplifier | MAX98357A |
| Station data | Station structure |
| Favourite storage | Preferences / NVS |
| User interface | Serial Monitor |
| Wi-Fi recovery | Event-based reconnect with exponential backoff |

***

## 2. Overall System Architecture

The application is organised into several functional layers.

```text
                   INTERNET
                       |
             +---------+---------+
             |                   |
       Radio Browser API    Radio Station
       Station Database     Audio Servers
             |                   |
             +---------+---------+
                       |
                    Wi-Fi
                       |
                 ESP32-S3
                       |
       +---------------+----------------+
       |               |                |
  Radio Browser    Station &         Audio
  API Manager      Favourite        Streaming
                   Manager           Engine
       |               |                |
       |               |          I²S Output
       |               |                |
       |             NVS          GPIO 5: BCLK
       |                            GPIO 6: LRC
       |                            GPIO 4: DOUT
       |                                |
       +--------------------------------+
                                        |
                                  MAX98357A
                                  I²S Amplifier
                                        |
                                     Speaker

                  Serial Monitor
                  User Interface
```

### 2.1 Software Architecture

The software consists of the following components:

| Component | Responsibility |
|---|---|
| Main application (`.ino`) | Application control, commands, station browsing and playback |
| `Station.h` | Common radio station data structure |
| `FavouriteManager.h` | Favourite Manager class declaration |
| `FavouriteManager.cpp` | Favourite storage and retrieval implementation |
| Radio Browser API | Provides station and country information |
| ESP32-audioI2S | Audio decoding and I²S streaming |
| Arduino Preferences | Persistent NVS storage |

The main application coordinates these components. The Favourite Manager is separated from the main sketch to keep persistent storage operations independent of the user interface and playback logic.

***

## 3. Hardware Requirements

### 3.1 Main Components

| Component | Description |
|---|---|
| ESP32-S3 DevKitC-1 | Main microcontroller board |
| ESP32-S3-WROOM-1-N16R8 | 16 MB Flash and 8 MB OPI PSRAM |
| MAX98357A | I²S digital audio amplifier |
| Speaker | Connected to the amplifier output |
| Wi-Fi network | Internet connectivity |
| USB cable | Programming and Serial Monitor |

### 3.2 MAX98357A Hardware Connections

The MAX98357A accepts digital audio through its I²S interface. It contains a DAC and Class-D amplifier, so a separate DAC is not required.

| ESP32-S3 | MAX98357A | Function |
|---|---|---|
| GPIO 5 | BCLK | I²S bit clock |
| GPIO 6 | LRC / WS | Left-right clock / word select |
| GPIO 4 | DIN | I²S audio data |
| 5V | VIN | Amplifier power |
| GND | GND | Common ground |
| Speaker | SPK+ / SPK− | Speaker output |

> **Important:** The speaker must be connected between SPK+ and SPK−. Neither speaker terminal should be connected directly to ESP32 ground.

The amplifier supply should be capable of providing sufficient current for the speaker and selected output power.

### 3.3 I²S Signal Description

- **BCLK:** Bit clock. Synchronises the serial audio bits.
- **LRC / WS:** Word select. Identifies the left and right audio channels.
- **DIN:** Digital audio data transmitted from the ESP32-S3 to the amplifier.

The application configures the audio library using:

```cpp
audio.setPinout(5, 6, 4);
```

The argument order is:

```cpp
audio.setPinout(BCLK, LRC, DOUT);
```

***

## 4. Software Requirements

### 4.1 Development Environment

| Software | Requirement |
|---|---|
| Arduino IDE | 2.3.10 |
| ESP32 Arduino Core | 3.3.12 |
| Target board | ESP32S3 Dev Module / appropriate ESP32-S3 board |
| Flash | 16 MB |
| PSRAM | OPI PSRAM enabled |
| Serial Monitor | 115200 baud |

The ESP32-audioI2S v4.x library requires a compatible ESP32 Arduino Core v3 environment and PSRAM support. The ESP32-S3 board must be configured appropriately.

### 4.2 Libraries

| Library | Purpose |
|---|---|
| `WiFi` | Wi-Fi connectivity |
| `WiFiClientSecure` | TLS connections |
| `HTTPClient` | HTTP/HTTPS requests |
| `ArduinoJson` | Parsing Radio Browser JSON responses |
| `Preferences` | Persistent NVS storage |
| `ESP32-audioI2S` | Audio decoding and playback |
| `Arduino` | Core Arduino functionality |
| `vector` | Dynamic collection management |

***

## 5. Project File Organisation

The project is organised into four main source files.

```text
ESP32_Internet_Radio/
│
├── 08_MAX98357_Internet_Radio.ino
│
├── Station.h
│
├── FavouriteManager.h
│
└── FavouriteManager.cpp
```

### 5.1 Main Application

`08_MAX98357_Internet_Radio.ino`

This is the main application file. It contains:

- Global variables and configuration.
- Wi-Fi connection and event handling.
- Radio Browser API communication.
- Country and station retrieval.
- Station search and pagination.
- Stream URL resolution.
- Audio playback and volume control.
- Favourite Manager integration.
- Serial command processing.
- Main application setup and loop.

### 5.2 Station.h — Common Station Data Structure

This header defines the `Station` structure shared by the main application and Favourite Manager.

```cpp
#ifndef STATION_H
#define STATION_H

#include <Arduino.h>

struct Station {
  String stationUUID;  // Unique station identifier; useful for favourites
  String name;         // Display name
  String streamURL;    // Actual audio streaming URL
  String codec;        // MP3, AAC, OGG, etc.
  String language;     // Station language
  String tags;         // Genre and other classifications

  int bitrate;  // Stream bitrate
  bool online;  // Last known station availability
};

#endif
```

#### Structure Members

| Member | Type | Description |
|---|---|---|
| `stationUUID` | `String` | Unique station identifier from Radio Browser |
| `name` | `String` | Station name displayed to the user |
| `streamURL` | `String` | Original or resolved audio stream URL |
| `codec` | `String` | Audio encoding format |
| `language` | `String` | Station language metadata |
| `tags` | `String` | Genre and other station classifications |
| `bitrate` | `int` | Stream bitrate |
| `online` | `bool` | Last known station availability |

The `Station` structure provides a consistent data format throughout the application.

For example, the main application can retrieve station information from the API and store it in a `Station` object. The same object can then be passed to the Favourite Manager.

The `online` field represents the last known availability information. It does not guarantee that the stream will be reachable when playback is attempted.

The `streamURL` field may contain the original station URL or Radio Browser's `url_resolved` value. The final playback URL may differ after HTTP redirection is resolved.

### 5.3 FavouriteManager.h — Class Declaration

This header declares the `FavouriteManager` class and its public and private members.

```cpp
#ifndef FAVOURITE_MANAGER_H
#define FAVOURITE_MANAGER_H

#include <Arduino.h>
#include <Preferences.h>
#include "Station.h"

class FavouriteManager {
public:
  static const int MAX_FAVOURITES = 20;

  bool begin();
  bool add(const Station& station);
  int count();
  bool get(int index, Station& station);
  bool remove(int index);

private:
  Preferences preferences;
  bool initialized = false;

  String makeKey(const char* prefix, int index);
  bool saveString(const char* key, const String& value);
};

#endif
```

#### Public Functions

| Function | Return type | Purpose |
|---|---|---|
| `begin()` | `bool` | Initialise the Preferences/NVS storage |
| `add()` | `bool` | Add a station to the favourites list |
| `count()` | `int` | Return the number of stored favourites |
| `get()` | `bool` | Retrieve a favourite station by index |
| `remove()` | `bool` | Remove a favourite station by index |

#### Private Members

| Member | Purpose |
|---|---|
| `preferences` | Arduino Preferences object used to access NVS |
| `initialized` | Tracks whether the manager has been initialised |
| `makeKey()` | Generates NVS key names |
| `saveString()` | Saves `String` values into NVS |

The class exposes only the operations required by the main application. Its storage implementation details remain private in `FavouriteManager.cpp`.

### 5.4 FavouriteManager.cpp — Storage Implementation

This file implements the Favourite Manager functions declared in `FavouriteManager.h`.

The implementation uses Arduino Preferences, which stores data in ESP32 Non-Volatile Storage (NVS).

The storage namespace is:

```text
"favourites"
```

Each favourite station is stored as a group of key-value pairs. The keys use a field prefix followed by the station index.

Examples:

```text
count
uuid0
name0
url0
codec0
lang0
tags0
rate0

uuid1
name1
url1
codec1
lang1
tags1
rate1
```

The exact key names are generated by the implementation.

#### Favourite Manager Operations

**Initialisation — `begin()`**

Initialises the Preferences storage and prepares the manager for subsequent operations.

**Adding a station — `add()`**

- Checks that the manager is initialised.
- Checks whether the station already exists using its UUID.
- Checks the maximum favourite limit.
- Saves the station fields into NVS.
- Updates the stored favourite count.

The maximum number of favourites is 20.

**Counting favourites — `count()`**

Returns the number of stored favourite stations.

**Retrieving a station — `get()`**

Reads the stored fields and reconstructs a `Station` object.

The retrieved station's `online` field is set to `false` because its current availability has not necessarily been checked.

**Removing a station — `remove()`**

- Removes the selected favourite.
- Shifts subsequent entries forward.
- Deletes the final unused keys.
- Updates the stored favourite count.

This keeps the favourite list indexed consecutively.

***

## 6. Development Stages

The project was developed incrementally, with each stage adding a functional capability.

| Stage | Development | Status |
|---|---|---|
| 1 | Radio Browser API integration and country retrieval | Complete |
| 2 | Country browsing and station listing | Complete |
| 3 | Internet radio audio playback | Implemented |
| 4 | Favourite Manager using NVS | Complete |
| 5 | Station search by name, tags and language | Complete |
| 6 | Physical display and input interface | Future |

### Stage 1 — Radio Browser API

The first stage establishes Internet connectivity and retrieves radio station information.

Main tasks:

- Connect the ESP32-S3 to Wi-Fi.
- Establish secure HTTPS communication.
- Retrieve the country list.
- Parse the JSON response.
- Store country information for subsequent browsing.

### Stage 2 — Country and Station Browsing

This stage allows users to browse radio stations by country.

Main tasks:

- List available countries.
- Filter countries by continent.
- Select a country.
- Retrieve stations associated with the selected country.
- Display station information.
- Implement pagination.

The application uses a page size of 15 stations.

### Stage 3 — Internet Audio Playback

This stage integrates ESP32-audioI2S with the MAX98357A amplifier.

Main tasks:

- Configure I²S pins.
- Initialise the audio library.
- Connect to the selected radio station.
- Decode the incoming audio stream.
- Output audio through the MAX98357A.
- Implement volume adjustment.
- Implement pause and resume.
- Monitor audio callbacks and buffering.

### Stage 4 — Favourite Manager

This stage introduces persistent station storage.

Main tasks:

- Define the shared `Station` structure.
- Implement `FavouriteManager`.
- Store favourite stations in NVS.
- Prevent duplicate stations using UUID.
- Retrieve and list favourites.
- Remove favourites.
- Play a saved favourite.

The favourite list remains available after the ESP32 is restarted or powered off.

### Stage 5 — Station Search

This stage introduces station searching by:

- Station name.
- Genre or tags.
- Language.

The application makes separate API requests for the three search criteria and merges the returned results.

Duplicate stations are removed using their station UUID.

Pagination is supported while search filtering is active.

### Stage 6 — Physical Display and Input Interface (Future)

This stage is reserved for future integration.

Possible hardware:

- TFT or OLED display.
- Rotary encoder.
- Push buttons.
- Matrix keypad.
- Additional user-interface controls.

The future interface should reuse the existing application functions rather than duplicating the Radio Browser API, Favourite Manager or audio playback logic.

A possible architecture is:

```text
             Physical User Interface
             Display / Buttons / Encoder
                        |
                 User Interface Layer
                        |
              Application Command Layer
                        |
       +----------------+----------------+
       |                |                |
 Radio Browser     Favourite         Audio
 API Manager       Manager           Manager
       |                |                |
       +----------------+----------------+
                        |
                     ESP32-S3
```

The Serial Monitor interface should remain available for debugging and development.

***

## 7. Radio Browser API

### 7.1 Introduction

Radio Browser is an online directory of Internet radio stations.

The ESP32-S3 uses its API to retrieve station information. It does not host or store the actual radio audio streams.

Official documentation: [https://docs.radio-browser.info/](https://docs.radio-browser.info/)

### 7.2 API Mirrors

The application uses multiple Radio Browser API mirrors:

```text
de1.api.radio-browser.info
de2.api.radio-browser.info
nl1.api.radio-browser.info
```

The application tries the available mirrors sequentially when a request fails.

This improves resilience against an individual API server being unavailable.

### 7.3 Country Retrieval

The country list is retrieved using:

```http
GET /json/countries?order=name&hidebroken=true&limit=250&offset=0
```

The parameters control:

| Parameter | Purpose |
|---|---|
| `order=name` | Sort countries by name |
| `hidebroken=true` | Exclude stations/country entries according to the API's broken-status filtering |
| `limit=250` | Maximum number of returned records |
| `offset=0` | Starting position |

The actual API response fields should be interpreted according to the Radio Browser API documentation.

### 7.4 Station Search

The application uses the station search endpoint:

```http
GET /json/stations/search
```

Typical search parameters include:

| Parameter | Purpose |
|---|---|
| `country` | Filter by country |
| `name` | Search station name |
| `tag` | Search station tags |
| `language` | Filter by language |
| `order` | Sort results |
| `reverse` | Reverse sort order |
| `hidebroken` | Exclude stations marked broken |
| `limit` | Maximum number of records |
| `offset` | Starting record |

The application uses separate requests for name, tag and language searches.

This is important because combining multiple filters in one API request applies the API's filter-combination behaviour, which is not equivalent to an OR search.

The application therefore:

1. Requests matching station names.
2. Requests matching tags.
3. Requests matching languages.
4. Merges the results.
5. Removes duplicates using station UUID.

The merged list follows the request-group order: name results, followed by tag results, followed by language results. It is not globally re-sorted by votes after merging.

### 7.5 JSON Response

Radio Browser returns station information in JSON format.

A simplified station record looks like this:

```json
{
  "stationuuid": "example-station-uuid",
  "name": "Example Radio",
  "url": "http://example.com/stream",
  "url_resolved": "http://example.com/resolved-stream",
  "codec": "MP3",
  "language": "English",
  "tags": "music,pop",
  "bitrate": 128,
  "lastcheckok": 1
}
```

The application extracts the following fields:

| JSON field | Application field |
|---|---|
| `stationuuid` | `stationUUID` |
| `name` | `name` |
| `url_resolved` | `streamURL` |
| `codec` | `codec` |
| `language` | `language` |
| `tags` | `tags` |
| `bitrate` | `bitrate` |
| `lastcheckok` | `online` |

The application uses `url_resolved` when available and falls back to `url`.

`stationuuid` is used as the unique station identifier. This is preferable to relying on a legacy numeric identifier when comparing records across API mirrors.

### 7.6 URL Encoding

Search terms may contain spaces or special characters.

For example:

```text
Classic Rock
```

must be URL encoded before being added to an HTTP request.

The application uses a `urlEncode()` helper function to encode query terms.

This prevents special characters from being interpreted as URL control characters.

### 7.7 Pagination

The application uses two important parameters:

- `n`: number of records to retrieve.
- `b`: starting offset.

The normal station listing requests 16 records:

```text
15 displayed records + 1 look-ahead record
```

The extra record helps determine whether another page is available.

For filtered searches, the application retrieves enough records from each independent search request to construct the requested page and determine whether more results are available.

***

## 8. HTTPS, TLS and API Communication

### 8.1 Secure API Requests

The application uses:

- `WiFiClientSecure`
- `HTTPClient`
- ESP32 certificate bundle support

The API connection uses HTTPS with certificate verification.

The application configures the secure client with the ESP32 certificate bundle rather than disabling certificate verification.

This is important because HTTPS without certificate verification does not reliably authenticate the remote server.

### 8.2 HTTP Request Flow

The general API request flow is:

```text
ESP32-S3
   |
   | Wi-Fi
   |
WiFiClientSecure
   |
   | TLS handshake
   |
Radio Browser API
   |
   | HTTPS response
   |
HTTPClient
   |
   | HTTP response body
   |
ArduinoJson
   |
   | JSON parsing
   |
Application data
```

The `getApiData()` function is responsible for API communication.

Its responsibilities include:

- Constructing the API URL.
- Establishing the secure connection.
- Setting request headers and timeouts.
- Sending the HTTP request.
- Reading the response body.
- Parsing JSON.
- Trying another API mirror if a request fails.

The application uses HTTP/1.0 through `http.useHTTP10(true)` and obtains the response body using `http.getString()` before JSON deserialization.

This means the complete response body is held in memory before it is parsed.

### 8.3 API Security Versus Audio Stream Security

An important distinction exists between the API connection and the actual audio stream.

**Radio Browser API:**

- Uses HTTPS.
- Uses TLS certificate verification.
- Protects the API request and response in transit.

**Radio station audio stream:**

- May use HTTP or HTTPS.
- Is handled by ESP32-audioI2S.
- May be redirected to another URL.
- Is not necessarily encrypted or certificate-verified by the application's API connection code.

The application attempts to resolve and upgrade HTTP URLs to HTTPS where possible, but it can fall back to the original URL if resolution fails.

Therefore, the application should not claim that every audio stream is encrypted.

***

## 9. Audio Streaming and Playback

### 9.1 ESP32-audioI2S Library

The project uses ESP32-audioI2S by schreibfaul1.

Official repository: [https://github.com/schreibfaul1/ESP32-audioI2S](https://github.com/schreibfaul1/ESP32-audioI2S)

The project uses version 4.0.1.

The library provides audio decoding and output functionality for supported ESP32 hardware and external audio devices.

The project uses it to decode Internet radio audio streams and transmit digital audio through I²S.

### 9.2 Audio Initialisation

The main audio object is:

```cpp
Audio audio;
```

The I²S pins are configured using:

```cpp
audio.setPinout(5, 6, 4);
```

The initial volume is set using:

```cpp
audio.setVolume(17);
```

The application uses a volume range of 0 to 21.

### 9.3 Starting Playback

The application uses:

```cpp
audio.connecttohost(url);
```

This initiates a connection to the specified audio stream.

A successful return from `connecttohost()` means that the connection process has been initiated. It does not guarantee that audio is already audible.

Actual playback depends on:

- Network connectivity.
- Server availability.
- Stream format compatibility.
- Successful audio decoding.
- I²S output configuration.
- Amplifier and speaker operation.

### 9.4 Audio Processing Loop

The application must call:

```cpp
audio.loop();
```

regularly from the main application loop.

This allows the audio library to process incoming network data, decode audio and maintain playback.

The application does not currently use `vTaskDelay(1)` in its main loop because testing showed smoother playback with that delay commented out.

### 9.5 Audio Information Callback

The application registers an audio information callback:

```cpp
void audioInfo(Audio::msg_t m) {
  Serial.printf("[AUDIO] %s: %s\n", m.s, m.msg);
}
```

It is registered using:

```cpp
Audio::audio_info_callback = audioInfo;
```

This callback reports information from the audio library, helping with playback diagnostics.

### 9.6 Volume Control

The application uses:

```cpp
audio.setVolume(volume);
```

The supported application volume range is 0–21.

### 9.7 Pause and Resume

The application uses:

```cpp
audio.pauseResume();
```

This toggles playback pause/resume behaviour.

### 9.8 Stopping Playback

The application uses:

```cpp
audio.stopSong();
```

This stops the current stream.

***

## 10. Stream URL Resolution and Redirect Handling

### 10.1 Why URL Resolution Is Required

Radio stations often publish URLs that redirect to another server or stream endpoint.

A station URL may return an HTTP redirect response instead of the actual audio stream.

Common redirect status codes include:

| Status code | Meaning |
|---|---|
| 301 | Moved Permanently |
| 302 | Found |
| 303 | See Other |
| 307 | Temporary Redirect |
| 308 | Permanent Redirect |

The application implements `resolveStreamURL()` to handle these responses.

### 10.2 Resolution Process

The function:

1. Receives the original station URL.
2. Creates a secure HTTP client.
3. Disables automatic redirect following.
4. Requests the original URL.
5. Checks the HTTP response status.
6. Reads the `Location` header when a redirect occurs.
7. Handles relative redirect URLs.
8. Follows supported redirect responses.
9. Returns the final resolved URL.

The implementation uses connection and HTTP timeouts to prevent the operation from waiting indefinitely.

### 10.3 HTTPS Upgrade Attempt

The application attempts to use HTTPS when resolving an HTTP station URL.

If resolution fails, the original URL is retained as a fallback.

This is useful because not every radio station supports HTTPS.

The fallback improves compatibility but means that some streams may remain unencrypted.

### 10.4 Playback URL

The application uses Radio Browser's `url_resolved` field where available, falling back to `url`.

The final URL selected for playback is stored in:

```cpp
currentStationURL
```

This is important for reconnecting to the same stream after Wi-Fi connectivity is restored.

***

## 11. Wi-Fi Connection and Recovery

### 11.1 Initial Connection

During setup, the application attempts to connect to the configured Wi-Fi network.

The initial connection process waits for up to approximately 20 seconds.

### 11.2 Wi-Fi Events

The application uses Wi-Fi event handling to monitor connection changes.

Important event flags include:

```cpp
volatile bool wifiConnected = false;
volatile bool wifiDisconnectedEvent = false;
volatile bool wifiGotIPEvent = false;
```

The Wi-Fi event callback updates these flags.

The main loop subsequently handles the reconnection process.

### 11.3 Automatic Reconnection

The application disables the built-in automatic reconnect mechanism:

```cpp
WiFi.setAutoReconnect(false);
```

It implements its own reconnection strategy with exponential backoff.

The retry delay progresses approximately as follows:

| Retry | Delay |
|---|---|
| 1 | 1 second |
| 2 | 2 seconds |
| 3 | 4 seconds |
| 4 | 8 seconds |
| 5 | 16 seconds |
| Subsequent retries | 30 seconds maximum |

The maximum retry delay is defined by:

```cpp
const unsigned long WIFI_RETRY_MAX = 30000;
```

### 11.4 Reconnecting the Audio Stream

When the ESP32 obtains an IP address again, the application checks whether it was previously playing a station.

If playback was active and `currentStationURL` is available, it reconnects:

```cpp
audio.connecttohost(currentStationURL.c_str());
```

The volume is then restored.

This allows the application to recover the previous stream without requiring the user to select the station again.

***

## 12. Favourite Manager and NVS Storage

### 12.1 Why NVS Is Used

The ESP32 Preferences library provides access to Non-Volatile Storage.

NVS allows favourite station information to survive:

- ESP32 reset.
- Power-off.
- Power-on.
- Application restart.

This is more appropriate than keeping favourites only in RAM.

### 12.2 Favourite Data

Each favourite stores the station information needed to reconstruct a `Station` object:

- Station UUID.
- Station name.
- Stream URL.
- Codec.
- Language.
- Tags.
- Bitrate.

The station's current online status is not treated as permanent data.

### 12.3 Maximum Capacity

The class defines:

```cpp
static const int MAX_FAVOURITES = 20;
```

The Favourite Manager therefore supports up to 20 saved stations.

### 12.4 Duplicate Prevention

The station UUID is used to identify duplicate favourites.

This avoids adding the same station multiple times.

### 12.5 Favourite Commands

The main application integrates the Favourite Manager with the Serial Monitor command interface.

| Command | Purpose |
|---|---|
| `v add <n>` | Add the selected station to favourites |
| `v count` | Display the number of favourites |
| `v get <n>` | Retrieve a favourite |
| `v list` | List saved favourites |
| `v remove <n>` | Remove a favourite |
| `v play <n>` | Play a favourite |

The application validates numeric command arguments before using them.

The Favourite Manager handles storage operations, while the command-processing layer handles user interaction and success/error messages.

***

## 13. Main Application Functions

The following describes the major functions and their responsibilities in the main application.

### 13.1 audioInfo()

Receives information messages from ESP32-audioI2S and prints them to the Serial Monitor.

Used for audio diagnostics.

### 13.2 resolveStreamURL()

Resolves station URLs by following supported HTTP redirects.

It handles relative redirect locations and attempts HTTPS resolution where possible.

### 13.3 playStation()

Responsible for playing a selected station.

Main responsibilities:

- Validate the station number.
- Convert the displayed station number into an array index.
- Retrieve the station's stream URL.
- Resolve the URL.
- Select the final playback URL.
- Save the URL into `currentStationURL`.
- Initiate playback using `audio.connecttohost()`.

The station numbering shown to the user is 1-based, while the underlying array index is 0-based.

The index calculation is:

```cpp
int index = number - currentOffset - 1;
```

### 13.4 playFavourite()

Retrieves a favourite station from NVS and uses the existing station playback function to start playback.

The current implementation temporarily places the favourite into `stations[0]` and adjusts the station offset/count to reuse `playStation(1)`.

This avoids duplicating playback logic.

One implementation detail to revisit during future refactoring is that the previous contents of `stations[0]` and `currentStationIndex` should be preserved or restored when this temporary substitution is performed.

### 13.5 getApiData()

Handles communication with the Radio Browser API.

Responsibilities:

- Build API requests.
- Connect to API mirrors.
- Establish HTTPS connections.
- Configure HTTP headers and timeouts.
- Retrieve the response body.
- Parse JSON.
- Handle request failures and try alternative mirrors.

### 13.6 listCountries()

Retrieves and displays the available countries.

It supports the country's browsing and filtering functions.

### 13.7 listStations()

Retrieves and displays stations for the selected country or search criteria.

Responsibilities include:

- Constructing station search requests.
- Retrieving station records.
- Parsing station information.
- Storing records in the station array.
- Applying pagination.
- Displaying station information.

The application uses a page size of 15 stations.

### 13.8 printHelp()

Displays the supported Serial Monitor commands.

### 13.9 processCommand()

Receives and processes Serial Monitor commands.

It handles the user's requests for:

- Country browsing.
- Station listing.
- Search.
- Playback.
- Volume adjustment.
- Pause/resume.
- Favourite operations.

This function acts as the command interface between the user and the application's functional modules.

### 13.10 WiFiEvent()

Handles Wi-Fi event notifications.

It updates the connection state flags so that the main loop can respond to connection changes.

### 13.11 handleWiFiReconnect()

Implements the Wi-Fi reconnection strategy.

It uses retry scheduling and exponential backoff.

When connectivity returns, it can reconnect the previously selected audio stream.

### 13.12 setup()

Initialises the application.

The major setup responsibilities include:

- Serial communication.
- Wi-Fi event registration.
- Wi-Fi connection.
- Audio initialisation.
- Audio callback registration.
- Favourite Manager initialisation.
- Application startup messages.

> **Implementation consideration:** The current `setup()` function returns early if the initial Wi-Fi connection fails. This means subsequent initialisation steps, including audio and help-menu setup, are skipped. This is a potential robustness improvement for a future revision.

### 13.13 loop()

The main application loop performs the following operations:

- Calls `audio.loop()` regularly.
- Processes Serial Monitor commands.
- Handles Wi-Fi recovery events.
- Monitors audio buffering.
- Reports buffer information periodically.

The application uses a periodic buffer reporting interval of approximately 10 seconds.

***

## 14. Memory and Data Management

### 14.1 Station Array

The application uses a fixed-size station array:

```cpp
#define STATIONS_PER_PAGE 15

Station stations[STATIONS_PER_PAGE];
int stationCount = 0;
int currentOffset = 0;
```

The array holds the stations for the current displayed page.

The application uses a fixed-size array to keep the number of displayed station objects bounded.

### 14.2 Country Storage

The application defines:

```cpp
#define MAX_COUNTRIES 250
```

This limits the number of countries stored by the application.

### 14.3 Search Result Merging

The search implementation retrieves results independently for name, tag and language.

The results are merged and deduplicated using station UUID.

The ordering is based on the sequence in which the search groups are merged. It should not be interpreted as one globally vote-sorted list.

### 14.4 JSON Memory Considerations

The current API implementation retrieves the complete HTTP response body using `http.getString()` before deserialising it.

This requires memory for the response body and the parsed JSON document.

If the application is expanded to retrieve significantly larger result sets, memory usage should be reviewed.

***

## 15. Serial Monitor Interface

The Serial Monitor is the current user interface.

It allows the user to operate the radio without a physical display or keypad.

The application supports commands for:

- Listing countries.
- Filtering countries.
- Selecting a country.
- Listing stations.
- Searching stations.
- Moving between pages.
- Playing stations.
- Controlling volume.
- Pausing/resuming playback.
- Managing favourites.

The exact command syntax is provided by `printHelp()` in the main sketch.

The Serial Monitor should remain available as a debugging interface even after Stage 6 introduces a physical user interface.

***

## 16. Common Streaming Problems and Solutions

### 16.1 Station URL Does Not Play

Possible causes:

- Station server is offline.
- URL is no longer valid.
- Station redirects to another server.
- Stream uses an unsupported format.
- Station requires a specific HTTP header.
- Network connection is unstable.

Solutions:

- Use Radio Browser's `url_resolved` field.
- Resolve redirects before playback.
- Attempt HTTPS where supported.
- Fall back to the original URL when resolution fails.
- Check the audio library callback messages.

### 16.2 API Request Fails

Possible causes:

- Wi-Fi is disconnected.
- API mirror is unavailable.
- DNS resolution fails.
- TLS certificate verification fails.
- HTTP request times out.

Solutions:

- Try another Radio Browser mirror.
- Check Wi-Fi connectivity.
- Verify the system certificate bundle configuration.
- Review HTTP status and error messages.
- Check timeout settings.

### 16.3 Audio Stops After Wi-Fi Disconnects

The application handles this through:

- Wi-Fi event notifications.
- Reconnection scheduling.
- Exponential backoff.
- Reconnection to `currentStationURL` after obtaining an IP address.

### 16.4 Audio Is Not Audible

Check the following:

- ESP32-S3 and MAX98357A share a common ground.
- MAX98357A receives its supply voltage.
- BCLK, LRC and DIN are connected correctly.
- The speaker is connected between SPK+ and SPK−.
- The selected stream is valid.
- The codec is supported.
- The audio library is processing its loop regularly.
- Volume is not set to zero.

### 16.5 connecttohost() Returns Successfully but There Is No Audio

A successful function return indicates that the connection process has started. It does not prove that the stream has been decoded and played.

Use the audio callback and network diagnostics to investigate the actual playback state.

***

## 17. Security and Reliability Considerations

### 17.1 Wi-Fi Credentials

Wi-Fi credentials should not be committed to a public repository.

Store credentials in a separate private configuration file or another suitable provisioning mechanism.

If real credentials have been exposed publicly, change the Wi-Fi password.

### 17.2 HTTPS Certificate Verification

Use certificate verification for Radio Browser API communication.

Avoid disabling TLS verification through insecure client configuration.

### 17.3 Audio Stream Encryption

Not all radio stations provide HTTPS.

The application may use HTTP fallback when HTTPS resolution fails. Users should understand that these streams are not encrypted in transit.

### 17.4 Station Availability

The Radio Browser API's `hidebroken` filter does not guarantee that a station will remain available when the ESP32 attempts playback.

Station availability can change at any time.

### 17.5 NVS Storage

Favourite stations are stored in NVS. The application should handle storage failures and invalid or incomplete stored records gracefully.

***

## 18. Future Development

The next major development stage is Stage 6: physical display and input integration.

Potential enhancements include:

- Display current station name.
- Display codec and bitrate.
- Display current volume.
- Show Wi-Fi connection status.
- Browse countries and stations using physical controls.
- Search stations through a keypad.
- Select and play favourites.
- Display playback and buffering status.

The existing application functions should be reused wherever possible. The future user interface should invoke the existing station browsing, search, playback and favourite functions.

Other possible future improvements include:

- More robust setup when Wi-Fi is initially unavailable.
- Improved playback-state detection.
- More detailed stream failure diagnostics.
- More efficient JSON processing for larger search results.
- Improved restoration of temporary station-array state in `playFavourite()`.

These are future enhancements, not prerequisites for the current working application.

***

## 19. Official References

**Radio Browser**

- API documentation: [https://docs.radio-browser.info/](https://docs.radio-browser.info/)
- API server information: [https://docs.radio-browser.info/](https://docs.radio-browser.info/)

**ESP32-audioI2S**

- GitHub repository: [https://github.com/schreibfaul1/ESP32-audioI2S](https://github.com/schreibfaul1/ESP32-audioI2S)
- Wiki: [https://github.com/schreibfaul1/ESP32-audioI2S/wiki](https://github.com/schreibfaul1/ESP32-audioI2S/wiki)

**Espressif**

- ESP32-S3 documentation: [https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/)
- Arduino-ESP32 documentation: [https://docs.espressif.com/projects/arduino-esp32/](https://docs.espressif.com/projects/arduino-esp32/)

**Arduino**

- Preferences library: [https://docs.arduino.cc/libraries/preferences/](https://docs.arduino.cc/libraries/preferences/)

***

## 20. Project Summary

The ESP32-S3 Internet Radio project demonstrates how an embedded microcontroller can combine Internet connectivity, REST API communication, JSON parsing, audio decoding, digital audio output and persistent storage.

The application is organised into reusable functional components:

- Radio Browser API communication for station discovery.
- A common `Station` structure for station data.
- A Favourite Manager for persistent NVS storage.
- ESP32-audioI2S for audio decoding and playback.
- Wi-Fi event handling for connection recovery.
- A Serial Monitor command interface for user interaction.

The current implementation provides a working foundation for an Internet radio. Stage 6 will extend the user interface with a physical display and input controls while retaining the existing application architecture.
