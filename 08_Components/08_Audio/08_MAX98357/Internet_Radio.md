# ESP32-S3 Internet Radio
## Technical Documentation

**Implementation basis:** Current project source files, including the main sketch, both provider adapters, the shared station model and the Favourite Manager.

- Main sketch: `08_MAX98357_Internet_Radio.ino`
- Shared data model: `Station.h`
- Radio Browser adapter: `RadioBrowser.h/.cpp`
- OnlineRadios adapter: `OnlineRadios.h/.cpp`
- Persistent favourites: `FavouriteManager.h/.cpp`

---

## 1. Project overview

This project is an Internet radio receiver built around an ESP32-S3. It retrieves station directories from either Radio Browser or OnlineRadios, lets the user browse and search stations through the Arduino Serial Monitor, and plays a selected station through an I²S MAX98357A amplifier.

The current implementation provides:

- Two selectable station-directory providers.
- Country listing and country selection.
- Optional country filtering by continent.
- Station browsing with page navigation.
- Provider-specific station search.
- Internet radio playback.
- HTTP-to-HTTPS upgrade attempt and manual redirect resolution before playback.
- Pause/resume, stop and volume control.
- Favourite station storage in ESP32 NVS.
- Wi-Fi reconnection with exponential retry backoff.
- Reconnection to the previous stream after Wi-Fi returns.

The Serial Monitor is the current user interface. A display and physical controls are planned for Stage 6.

## 2. System architecture

```text
                         INTERNET
                 +-----------+------------+
                 |                        |
          Radio Browser API          OnlineRadios API
          (directory data)            (directory data)
                 |                        |
                 +-----------+------------+
                             |
                       ESP32 Wi-Fi
                             |
                      ESP32-S3 application
                             |
       +---------------------+-----------------------+
       |                     |                       |
  Serial command        Provider adapters        Audio player
  interface             RadioBrowser             ESP32-audioI2S
  processCommand()      OnlineRadios                  |
       |                     |                  audio.loop()
       |                Station mapping              |
       |                     |                   I²S signals
       |                     |                       |
       |                Station[]                MAX98357A
       |                                             |
       +---- FavouriteManager / Preferences       Speaker
                         (NVS)
```

### 2.1 Software responsibilities

| File/component | Responsibility |
|---|---|
| `08_MAX98357_Internet_Radio.ino` | Application state, Serial commands, provider selection, station browsing, playback, Wi-Fi recovery and main loop |
| `Station.h` | Common station data structure used by both providers and favourites |
| `RadioBrowser.h/.cpp` | Radio Browser HTTPS requests, country/station parsing, search, deduplication and pagination |
| `OnlineRadios.h/.cpp` | OnlineRadios API requests, response mapping, search and pagination |
| `FavouriteManager.h/.cpp` | Save, retrieve, count and remove favourite stations in NVS |
| ESP32-audioI2S | Stream handling, supported audio decoding and I²S output |
| Arduino `Preferences` | ESP32 NVS access for favourites |

The provider adapters return the same `Station` model. This lets the main application use one station list and one playback implementation regardless of the active directory.

## 3. Hardware requirements

### 3.1 Main hardware

| Item | Project configuration |
|---|---|
| MCU board | ESP32-S3 DevKitC-1 |
| Module | ESP32-S3-WROOM-1-N16R8 |
| Flash | 16 MB |
| PSRAM | 8 MB OPI |
| Audio amplifier | MAX98357A I²S Class-D module |
| Speaker | Compatible passive speaker |
| Network | Wi-Fi with Internet access |
| Programming/debug | USB connection and Serial Monitor |

### 3.2 I²S wiring

The pin definitions in the current sketch are:

```cpp
#define I2S_BCLK 5
#define I2S_LRC  6
#define I2S_DOUT 4
```

| ESP32-S3 | MAX98357A | Signal |
|---|---|---|
| GPIO 5 | BCLK | I²S bit clock |
| GPIO 6 | LRC / WS | Word select / left-right clock |
| GPIO 4 | DIN | I²S data output |
| 5V supply | VIN | Amplifier supply (subject to module specification) |
| GND | GND | Common ground |
| Speaker terminals | SPK+ and SPK− | Amplified speaker output |

The sketch configures the library with:

```cpp
audio.setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
```

**Important:** Connect the speaker between SPK+ and SPK−. These are bridge-tied amplifier outputs; do not connect either speaker terminal to ESP32 ground. Provide a suitable supply and common ground.

## 4. Software requirements

The repository implementation uses the Arduino framework and these libraries/interfaces:

| Software/library | Use |
|---|---|
| Arduino IDE | Build, upload and Serial Monitor |
| Arduino-ESP32 core | ESP32-S3 platform support |
| ESP32-audioI2S by schreibfaul1 | Internet audio stream and I²S playback |
| ArduinoJson | Parse provider JSON |
| `WiFi.h` | Wi-Fi station mode and events |
| `WiFiClientSecure.h` | TLS connections |
| `HTTPClient.h` | HTTPS GET requests |
| `Preferences.h` | NVS favourite storage |
| `vector` | Temporary provider result collections |

The main sketch uses a Serial Monitor baud rate of **115200** and reads commands terminated by a newline. The project requires PSRAM support for the audio-library configuration used by the target board. Confirm the exact board package and library versions against the versions installed in the build environment; this document does not assume a version not pinned in the source.

## 5. Provider selection and common station model

### 5.1 Provider state

The main sketch declares two provider objects and an active-provider state:

```cpp
RadioBrowser radioBrowser;
OnlineRadios onlineRadios;

enum RadioProvider {
  PROVIDER_RADIO_BROWSER,
  PROVIDER_ONLINE_RADIOS
};

RadioProvider activeProvider = PROVIDER_RADIO_BROWSER;
```

Radio Browser is the startup default. The Serial command `r` calls `toggleRadioProvider()` to switch to the other provider.

When switching, the function clears the selected country, country code, search filter, page offset, station count and displayed-country indices. The user must run `c` again and select a country for the newly selected provider.

### 5.2 Shared Station structure

The current `Station.h` defines:

| Field | Meaning |
|---|---|
| `stationUUID` | Stable station identifier used by the application and favourites |
| `name` | Station display name |
| `streamURL` | Stream URL passed to playback after URL resolution/fallback |
| `favicon` | Station logo/image URL |
| `codec` | Codec or content-type-derived format label |
| `language` | Station language, when supplied by the provider |
| `tags` | Genre and other tags, stored as a string |
| `bitrate` | Bitrate in kbps when supplied |
| `online` | Last-known availability flag when supplied |

Radio Browser populates most of these fields directly. OnlineRadios does not supply the same metadata: its adapter leaves language empty, bitrate at 0 and online false, because those values are not present in the station response fields used by this implementation.

OnlineRadios IDs are prefixed with `onlineradios:` before being stored in `stationUUID`. This prevents numeric IDs from that provider from colliding with Radio Browser UUIDs.

## 6. Radio directory APIs

The two providers are directory services, not audio decoders. They supply station metadata and stream URLs. The ESP32-audioI2S library separately connects to and decodes the selected audio stream.

### 6.1 Radio Browser

Official documentation: [Radio Browser API documentation](https://docs.radio-browser.info/)

The adapter uses HTTPS API mirrors in this order:

1. `de1.api.radio-browser.info`
2. `de2.api.radio-browser.info`
3. `nl1.api.radio-browser.info`

For each request, `RadioBrowser::getApiData()` tries the mirrors in order until it receives a successful HTTP response and valid JSON. The request uses the ESP32 built-in CA certificate bundle, a 20-second HTTP timeout, a 10-second connection timeout and the application User-Agent.

The country request is:

```text
/json/countries?order=name&hidebroken=true&limit=250&offset=0
```

Country response fields used:

- `name`: country name.
- `iso_3166_1`: two-letter country code.
- `stationcount`: station count.

Station records are requested from:

```text
/json/stations/search
```

The normal country listing adds `countrycode`, `hidebroken=true`, `order=votes`, `reverse=true`, `limit` and `offset`. The adapter requests one extra record (`pageSize + 1`) to determine whether another page exists.

Station fields mapped by the adapter include:

| Radio Browser JSON field | `Station` field |
|---|---|
| `stationuuid` | `stationUUID` |
| `name` | `name` |
| `url_resolved` | `streamURL` |
| `url` | Fallback for `streamURL` if `url_resolved` is empty |
| `favicon` | `favicon` |
| `codec` | `codec` |
| `language` | `language` |
| `tags` | `tags` |
| `bitrate` | `bitrate` |
| `lastcheckok` | `online` (`true` when equal to 1) |

#### Radio Browser search

The `f <keyword>` command makes three independent API searches for the selected country:

- `name=<keyword>`
- `tag=<keyword>`
- `language=<keyword>`

Each result set is merged into one collection and deduplicated using `stationUUID`. The adapter then applies the requested offset locally to the combined collection. The current implementation requires all three requests to succeed; if one fails, it reports an incomplete search and returns failure.

The combined result order follows the order in which the three result sets are fetched and merged. It should not be interpreted as one globally vote-sorted result set.

### 6.2 OnlineRadios

Official API documentation: [OnlineRadios API](https://www.onlineradios.app/radio-api)  
Service website: [OnlineRadios](https://www.onlineradios.app/)

The adapter uses this API base URL:

```text
https://www.onlineradios.app/api/v1
```

The current implementation uses these endpoints:

- `GET /countries`
- `GET /stations?country=<code>&hls=false&limit=<n>&offset=<n>`
- Optional search parameter: `q=<search text>`

The country parser accepts either a `countries` array in an object or a top-level array. It maps:

- `name` to country name.
- `code`, with `country` as a fallback, to the country code.
- `stations` to station count.

Country codes are normalised to uppercase for the application.

For station requests, the adapter converts the two-letter country code to lowercase and adds `hls=false`, so HLS entries are excluded. The current page size is 15, within the API's supported limit. When a search filter is supplied, it is passed as `q`; the adapter validates a length of 2–80 characters.

The station response is expected to contain a `stations` array. Fields are mapped as follows:

| OnlineRadios JSON field | `Station` field / handling |
|---|---|
| `id` | Prefixed as `onlineradios:<id>` in `stationUUID` |
| `name` | `name` |
| `stream_url` | `streamURL` |
| `logo_url` | `favicon` |
| `content_type` | Interpreted to set `codec` |
| `tags` (array) | Joined into a comma-separated `tags` string |
| Not supplied by this adapter | `language = ""` |
| Not supplied by this adapter | `bitrate = 0` |
| Not supplied by this adapter | `online = false` |

The codec mapping recognises content types containing MPEG/MP3, AAC, OGG/Opus and FLAC. Otherwise it retains the content-type string or uses `Unknown`.

The adapter determines whether another page exists by checking whether `next_offset` is non-null in the API response. This differs from Radio Browser's extra-record technique.

### 6.3 Provider behaviour comparison

| Capability | Radio Browser | OnlineRadios |
|---|---|---|
| API base | Multiple Radio Browser mirrors | `www.onlineradios.app/api/v1` |
| Country endpoint | `/json/countries` | `/countries` |
| Station endpoint | `/json/stations/search` | `/stations` |
| Country code | Uppercase ISO code in `countrycode` | Lowercase ISO code in `country` |
| Search | Separate name, tag and language requests | `q` search passed to provider |
| Search metadata | Name, tags and language | Name and tags as described by provider |
| Pagination | Offset/limit; fetch one extra record | Offset/limit; use `next_offset` |
| HLS filtering | Not explicitly applied in this adapter | `hls=false` |
| UUID/ID | Radio Browser station UUID | Provider numeric ID prefixed with `onlineradios:` |
| Language/bitrate/online | Populated from Radio Browser fields | Left empty/zero/false by current adapter |

Do not assume the same search matching, metadata completeness or sort order across providers.

## 7. HTTPS, JSON and request handling

### 7.1 HTTPS and certificate validation

Both provider adapters create a `WiFiClientSecure` and call:

```cpp
tlsClient.useBuiltinCACertBundle();
```

They then use `HTTPClient` to issue HTTPS GET requests. This enables certificate-chain verification against the ESP32 Arduino Core's built-in CA bundle. The implementation does not use `setInsecure()`.

The Radio Browser adapter tries its configured mirrors. The OnlineRadios adapter connects to its single configured API host and reports failure if the request or JSON parsing fails.

### 7.2 JSON parsing

The adapters use ArduinoJson's `JsonDocument` and map the fields they need into C++ structures. The main sketch receives `std::vector<Station>` from either adapter and copies at most 15 records into the fixed `stations[]` array.

Radio Browser's adapter reads the HTTP body into a `String` before deserialising it. OnlineRadios does the same. This is simple and makes diagnostics easy, but it means memory is needed for both the response payload and the parsed JSON document during processing.

### 7.3 Directory API security is not stream security

The HTTPS connection described above protects directory API requests. It does **not** guarantee that the selected radio's audio stream is encrypted. A station may provide HTTP, HTTPS or a redirect to another host. Stream TLS behaviour depends on the final stream URL and the audio library's implementation.

## 8. Country browsing and continent filtering

The application stores provider country results in separate arrays:

- `countries[]` for Radio Browser.
- `onlineCountries[]` for OnlineRadios.

The displayed-country index arrays preserve the visible numbering after filtering. This matters because a displayed country number may not equal its original array index.

The command `c` lists all countries. The optional `c 1` through `c 6` arguments filter the displayed countries by continent:

| Number | Continent |
|---:|---|
| 1 | Asia |
| 2 | Europe |
| 3 | Africa |
| 4 | North America |
| 5 | South America |
| 6 | Oceania |

The continent lookup is implemented by `RadioBrowser::getCountryContinent()` and is reused for both providers. It uses a country-code mapping in the source; it is not a geographic service supplied by OnlineRadios.

After listing countries, `s <n>` selects a displayed country. The selected name and country code are saved, the search filter and page offset are reset, and `listStations()` is called.

## 9. Station browsing, filtering and pagination

The application uses:

```cpp
#define STATIONS_PER_PAGE 15
Station stations[STATIONS_PER_PAGE];
```

Only the current page is stored in the main station array. The station number printed to the user is based on `currentOffset` plus the page-local index.

### 9.1 `listStations()`

This function:

1. Clears the current station count and next-page flag.
2. Checks that a country is selected and its country code has two characters.
3. Prints the active search filter, if any.
4. Calls `radioBrowser.getStations()` or `onlineRadios.getStations()`, according to `activeProvider`.
5. Copies up to 15 returned stations into `stations[]`.
6. Prints station name, codec, bitrate, language, tags, status, stream URL and favicon.
7. Reports the current country, offset and stored station count.

### 9.2 `n` and `b` pagination commands

The next-page command checks `hasNextPage` before increasing `currentOffset` by 15. The previous-page command checks that the offset is not already zero before subtracting 15.

Both commands save the old offset and page flag. If the requested page returns no stations, the previous pagination state is restored and an error is printed.

### 9.3 `f <keyword>` search command

Search requires a selected country. It stores the text after `f` in `stationNameFilter`, resets the offset to zero and calls `listStations()`.

Entering `f` without a keyword clears the filter and reloads the unfiltered station list.

Search behaviour is provider-specific as described in Section 6. In particular, OnlineRadios requires 2–80 characters for a non-empty query, whereas Radio Browser makes three separate searches.

## 10. Audio playback

### 10.1 Audio initialisation

The main sketch creates:

```cpp
Audio audio;
```

During successful Wi-Fi setup it registers `audioInfo()`, configures the I²S pins and sets the initial volume:

```cpp
Audio::audio_info_callback = audioInfo;

audio.setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
audio.setVolume(audioVolume);
```

The initial application volume is 17. The command handlers constrain the volume to the range 0–21.

### 10.2 `playStation(int number)`

This is the common playback entry point for a station in the current page.

The function:

1. Converts the displayed station number into a page-array index using `number - currentOffset - 1`.
2. Validates the index and checks that the station has a stream URL.
3. Stops the previous stream.
4. Retains the original stream URL.
5. If the URL begins with `http://`, attempts an HTTPS version for redirect resolution.
6. Calls `resolveStreamURL()`.
7. Uses the resolved URL when available; otherwise falls back to the original URL.
8. Saves the chosen playback URL in `currentStationURL` for Wi-Fi recovery.
9. Calls `audio.connecttohost()`.
10. On a successful initiation, marks `isPlaying` true and applies the current volume.

A successful return from `connecttohost()` means the library accepted/initiated the connection; it does not by itself prove that audio is already audible.

### 10.3 `playFavourite(int number)`

This function retrieves the selected favourite from NVS. It temporarily places the retrieved record in `stations[0]`, sets the offset and station count so that `playStation(1)` can be reused, and then restores the previous offset and station count.

This reuses the same URL resolution and playback path instead of implementing a second player.

### 10.4 Audio callback

`audioInfo(Audio::msg_t m)` prints library messages in the form:

```text
[AUDIO] <message type>: <message>
```

These messages are useful for diagnosing stream connection, decoder and playback behaviour.

### 10.5 Main audio servicing

The main loop calls `audio.loop()` continuously. The audio library needs frequent servicing to receive data, decode it and keep the I²S output supplied. Avoid adding long blocking delays or lengthy synchronous operations to the main loop while audio is playing.

The current sketch leaves `vTaskDelay(1)` commented out. In the user's playback testing, removing that delay produced smoother playback. Treat this as an observed result for this implementation rather than a universal rule for every FreeRTOS audio application.

## 11. Stream URL resolution and redirects

### 11.1 Why resolve a stream URL?

Some station URLs are redirecting URLs rather than the final stream endpoint. The main sketch implements `resolveStreamURL(const String& originalURL)` to inspect the HTTP response before passing a URL to the audio library.

### 11.2 Resolution sequence

The current implementation:

1. Creates a `WiFiClientSecure` and enables the built-in CA bundle.
2. Creates an `HTTPClient`.
3. Collects the `Location` response header.
4. Disables automatic redirect following so the application can inspect the response.
5. Sets 10-second connect and request timeouts.
6. Issues a GET request.
7. Uses the original URL for HTTP 200.
8. For redirect responses 301, 302, 303, 307 or 308, reads the `Location` header.
9. Converts a relative path beginning with `/` into an absolute URL using the original URL's scheme and host.
10. Returns the resulting URL, or an empty string if resolution fails.

This implementation inspects the redirect response and returns its Location target; it does not implement an unlimited multi-hop redirect loop.

### 11.3 HTTPS upgrade and fallback

If the station URL starts with `http://`, `playStation()` first constructs an `https://` version for the resolution attempt. If resolution returns a URL, that URL is used. If not, playback falls back to the original station URL.

The fallback improves compatibility with stations that do not support HTTPS. It also means that the final audio stream may be unencrypted. The HTTPS upgrade attempt is not proof that the destination supports HTTPS or that every subsequent redirect is secure.

## 12. Wi-Fi connection and recovery

### 12.1 Startup connection

The sketch registers `WiFiEvent()`, disables the built-in automatic reconnect mechanism and starts station-mode Wi-Fi. The initial connection wait is limited to 20 seconds.

If Wi-Fi is not connected after that wait, `setup()` prints an error and returns before audio initialisation and help-menu printing. The main `loop()` still exists, but audio setup has not completed. This is a current startup limitation to bear in mind.

### 12.2 Wi-Fi event flags

The event callback handles:

- `ARDUINO_EVENT_WIFI_STA_DISCONNECTED`: clears `wifiConnected` and sets `wifiDisconnectedEvent`.
- `ARDUINO_EVENT_WIFI_STA_GOT_IP`: sets `wifiConnected` and `wifiGotIPEvent`.

The callback sets flags; `handleWiFiReconnect()` processes them in the main loop.

### 12.3 Exponential retry

The retry delay starts at 1,000 ms and doubles after each retry, with a maximum of 30,000 ms. The next retry time is scheduled using `millis()`.

When a GOT_IP event is processed, the retry delay is reset to one second and the next retry timestamp is cleared.

### 12.4 Restoring playback

If playback was active and `currentStationURL` is not empty when Wi-Fi returns, the handler calls `audio.connecttohost(currentStationURL.c_str())` and restores the volume. The stored URL is the URL chosen by `playStation()`, including its resolved URL or fallback.

## 13. Favourite Manager and NVS

### 13.1 Storage design

The Favourite Manager uses Arduino `Preferences` and opens the NVS namespace `favourites`. The stored `count` value tracks the number of saved stations.

The maximum is:

```cpp
static const int MAX_FAVOURITES = 20;
```

Each favourite is stored as separate NVS keys indexed by its position. Fields include UUID, name, stream URL, favicon, codec, language, tags and bitrate. The online flag is not persisted; it is set to false when a favourite is loaded.

### 13.2 Duplicate handling

Before adding a station, `add()` checks that its station UUID is not empty and compares it with the UUIDs already stored. This prevents the same provider station from being added twice.

Because OnlineRadios IDs are prefixed with `onlineradios:`, they remain distinct from Radio Browser UUIDs.

### 13.3 Favourite API

| Method | Purpose |
|---|---|
| `begin()` | Open NVS namespace and initialise/check the stored count |
| `add(const Station&)` | Validate, reject duplicates and save a station |
| `count()` | Return the number of saved favourites |
| `get(int index, Station&)` | Retrieve a favourite using a zero-based internal index |
| `remove(int index)` | Remove a favourite and shift later entries down |

The command interface presents favourite numbers starting at 1. The manager's `get()` and `remove()` methods use zero-based indices internally.

## 14. Serial Monitor command reference

**Serial Monitor settings:** 115200 baud, newline line ending.

| Command | Function | Notes |
|---|---|---|
| `?` | Display help | Prints current provider and command list |
| `r` | Toggle radio provider | Switches Radio Browser ↔ OnlineRadios; resets country/search/page state |
| `c` | List countries | Uses the active provider |
| `c 1` … `c 6` | List countries by continent | 1 Asia, 2 Europe, 3 Africa, 4 North America, 5 South America, 6 Oceania |
| `s <n>` | Select country | Number refers to the currently displayed country list |
| `f <keyword>` | Search stations | Requires a selected country; provider search semantics differ |
| `f` | Clear search filter | Reloads unfiltered stations for the selected country |
| `n` | Next station page | Only when another page is available |
| `b` | Previous station page | Only when not already on the first page |
| `p <n>` | Play station | Number is the station number shown on the current page |
| `t` | Toggle pause/resume | Calls `audio.pauseResume()` |
| `x` | Stop playback | Stops audio and clears playback state/index |
| `+` | Increase volume | Maximum 21 |
| `-` | Decrease volume | Minimum 0 |
| `v add <n>` | Add station to favourites | Uses the displayed station number on the current page |
| `v remove <n>` | Remove favourite | Favourite number is 1-based |
| `v count` | Show favourite count | Reports number stored |
| `v get <n>` | Retrieve/display favourite | User-facing number is 1-based |
| `v list` | List saved favourites | Displays station metadata |
| `v play <n>` | Play favourite | Favourite number is 1-based |

### 14.1 Important command-numbering details

- Country numbers are based on the currently displayed country list, including any continent filter.
- Station numbers are based on the current page and are converted using `currentOffset`.
- `v add <n>` refers to the station number on the current page, not a favourite number.
- Favourite command numbers are displayed starting at 1. The manager converts these to zero-based indices internally.
- `r` changes the directory provider, not the audio decoder or the active speaker hardware. It clears browsing state, so list countries again with `c`.

**Source/help-text note:** The current `printHelp()` text labels `v get <n>` as “0-based”. That description does not match the command handler, which subtracts one from the entered number. The command table above documents the behaviour implemented by `processCommand()`; the help string in the sketch should also be corrected to say “1-based”.

## 15. Buffer monitoring and streaming reliability

The main loop periodically checks the audio input buffer while `isPlaying` is true. The interval is 10 seconds. It compares the current filled-buffer value with the last reported value and prints buffer percentage and filled/free/total values when the change reaches the configured threshold (5,000 bytes).

The buffer report is diagnostic information. It does not itself increase the buffer size or repair a slow station.

### 15.1 Practical streaming considerations

- Keep `audio.loop()` running frequently.
- Avoid blocking delays in the main loop.
- Network throughput must be sufficient for the station's bitrate.
- A station may be online in a directory but unavailable when playback is attempted.
- Redirects, server load, DNS, Wi-Fi quality and codec compatibility can all affect playback.
- A “slow stream” message can indicate that incoming network data is not arriving quickly enough; it does not necessarily indicate a decoder defect.
- Do not perform frequent, heavy Serial output or expensive synchronous work during playback.

The user's testing found that removing the one-tick `vTaskDelay(1)` from the main loop improved playback smoothness. Keep the buffer-monitoring code lightweight.

## 16. Development stages and current status

The project has been developed incrementally so that directory access, playback and user-interface work can be tested separately.

| Stage | Scope | Status |
|---:|---|---|
| 1 | Country listing and country selection | Completed |
| 2 | Station data model and paginated station browsing | Completed |
| 3 | Internet radio playback and stream compatibility testing | Implemented and tested |
| 4 | Favourite station management with NVS persistence | Implemented and tested |
| 5 | Station search and pagination of search results | Implemented and tested |
| Provider extension | Add OnlineRadios alongside Radio Browser | Implemented in current source |
| 6 | Display and physical user interface | Future work |

### Stage 6 — Display and Physical User Interface

Stage 6 is intentionally reserved for later development. Potential features include:

- Display the active provider, country and station name.
- Show codec, bitrate when available, volume and Wi-Fi status.
- Display playback and buffering status.
- Browse countries and stations using physical input.
- Search using a keypad or on-screen keyboard.
- Browse, select and play favourites.
- Provide feedback for invalid commands and network failures.

The preferred architecture is to keep the existing provider adapters, shared `Station` structure, playback functions and Favourite Manager independent of the user-interface implementation. The display and physical controls should call the existing application functions rather than duplicate their logic. The Serial Monitor can remain as a diagnostic interface.

## 17. Limitations and follow-up considerations

These points describe current implementation boundaries; they are not claims that the application already handles them.

1. **Startup without Wi-Fi:** `setup()` returns before audio initialisation if the initial 20-second Wi-Fi wait fails. A future revision could initialise audio and the command interface regardless, then let the reconnect handler establish connectivity.
2. **OnlineRadios metadata:** Language, bitrate and online status are not populated by the current adapter. The UI should avoid presenting zero/empty values as confirmed station properties.
3. **Provider search differences:** Radio Browser searches name, tag and language separately; OnlineRadios uses `q`. Results are not guaranteed to be equivalent.
4. **Redirect handling:** The current resolver inspects one redirect response and handles a relative Location. It does not follow an arbitrary chain of redirects.
5. **Stream TLS:** Directory API TLS verification does not establish that the final audio stream is encrypted or that the audio library validates every stream certificate.
6. **Synchronous HTTP:** Provider requests and redirect resolution are synchronous. They can temporarily delay other main-loop work while a request is in progress.
7. **NVS write checks:** The Favourite Manager checks for key presence after writes. For future hardening, review every Preferences return value and consider recovery from partially written records.
8. **Help text:** Correct the `v get` zero-based description in `printHelp()` to match the 1-based command parsing.

## 18. Credentials and repository hygiene

The current main sketch contains Wi-Fi credentials as source-code constants. If these are real credentials, change the Wi-Fi password if the values have been exposed beyond a trusted environment, and move credentials out of tracked source files (for example, into an ignored local configuration header). Do not publish passwords in documentation, examples or commits.

## 19. Official references

- [Radio Browser API documentation](https://docs.radio-browser.info/)
- [OnlineRadios API documentation](https://www.onlineradios.app/radio-api)
- [OnlineRadios website](https://www.onlineradios.app/)
- [ESP32-audioI2S repository](https://github.com/schreibfaul1/ESP32-audioI2S)
- [ESP32-audioI2S Wiki](https://github.com/schreibfaul1/ESP32-audioI2S/wiki)
- [Arduino-ESP32 documentation](https://docs.espressif.com/projects/arduino-esp32/)
- [ESP32-S3 technical documentation](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/)
- [Arduino Preferences library](https://docs.arduino.cc/libraries/preferences/)

OnlineRadios requires attribution with a visible link to its service when using its directory data. Keep the OnlineRadios link in this documentation and in any future UI/about screen that uses the provider.

## 20. Project summary

The current ESP32-S3 Internet Radio is a provider-independent application at the station-model and playback layers. Radio Browser and OnlineRadios each implement their own API adapter and translate directory records into the shared `Station` structure. The main sketch handles provider selection, country and station browsing, search, pagination, playback, Serial commands and Wi-Fi recovery. The Favourite Manager stores station details in NVS so favourites survive resets and power cycles.

Stage 6 can add a display and physical controls without replacing the provider adapters or audio playback implementation.

---

# Fixing Protocol-Relative HLS Segment URLs in ESP32-audioI2S

## 1. Background

During testing of the ESP32-S3 Internet Radio, the Qingting FM HLS station below could not play correctly:

HLS playlist URL: <https://ls-hw.qtfm.cn/live/20500149/64k.m3u8?format=aac>

The playlist was retrieved successfully, but its audio segment URLs used a format that the installed ESP32-audioI2S library did not handle correctly.

An example of a segment URL returned by the playlist was:

```txt
//ls-hw-ot.qtfm.cn/live/20500149/64k/....aac
```

This URL format is known as a **protocol-relative URL** or **network-path reference**. Unlike a complete URL, it does not specify the protocol (`http` or `https`). The client is expected to reuse the protocol of the playlist URL.

For this particular playlist, the correct segment URL should be:

```txt
https://ls-hw-ot.qtfm.cn/live/20500149/64k/....aac
```


## 2. Root Cause

The ESP32-audioI2S library processes the URLs contained in an HLS playlist in the function `Audio::accomplish_m3u8_url()`.

The original URL-resolution logic handles common URL formats, including:

| URL format | Example | Meaning |
|---|---|---|
| Absolute URL | `https://host.com/audio.aac` | Complete URL with protocol and hostname |
| Root-relative URL | `/audio/segment.aac` | Path relative to the current hostname |
| Relative URL | `segment.aac` | Path relative to the playlist location |
| Protocol-relative URL | `//other-host.com/audio.aac` | New hostname, reusing the current protocol |

The original implementation did not correctly distinguish a protocol-relative URL beginning with `//` from a root-relative URL beginning with `/`.

Consequently, a segment URL could be constructed using the wrong hostname/path combination, preventing the library from retrieving the actual audio segment.

## 3. Code Modification

A small modification was made to the library's `Audio.cpp` file, inside `Audio::accomplish_m3u8_url()`.

The new code was inserted after the current playlist host had been copied into the temporary URL buffer:

```cpp
        if (!m_linesWithURL[i].starts_with("http")) { //  playlist:   http://station.com/aaa/bbb/xxx.m3u8
                                                      //  chunklist:  http://station.com/aaa/bbb/ddd.aac
                                                      //  result:     http://station.com/aaa/bbb/ddd.aac
            tmp = m_m3u8_host;
```

Insert the following block immediately after that statement and before the existing relative-URL handling:

```cpp
// Handle protocol-relative URLs: //other-host/path/file.aac
if (m_linesWithURL[i].starts_with("//")) {
    int idx = tmp.index_of(':');
    if (idx >= 0) {
        tmp[idx + 1] = '\0';
        tmp.append(m_linesWithURL[i].get());
        m_linesWithURL[i].clone_from(tmp);
    }
    continue;
}
```

The original URL-resolution code following this new block remains unchanged.

## 4. How the Fix Works

The fix uses the protocol from the original playlist URL and combines it with the hostname and path from the protocol-relative segment URL.

For example:

- Original playlist host: `https://ls-hw.qtfm.cn`
- Segment URL from playlist: `//ls-hw-ot.qtfm.cn/live/20500149/64k/segment.aac`

The code performs the following operations:

1. `tmp` initially contains the playlist host, such as `https://ls-hw.qtfm.cn`.
2. `index_of(':')` locates the colon after the protocol name.
3. `tmp[idx + 1] = '\0'` terminates the string immediately after the colon. This retains `https:` and removes the original hostname.
4. `tmp.append(...)` appends the protocol-relative segment URL.
5. `clone_from(tmp)` replaces the original segment URL with the completed URL.
6. `continue` skips the original relative-URL processing for this entry.

The resulting URL is:

```http
https://ls-hw-ot.qtfm.cn/live/20500149/64k/segment.aac
```


The protocol is preserved from the playlist, while the segment hostname is taken from the playlist entry.

## 5. Test Results

The modification was tested using the Qingting FM HLS station.

Test playlist: <https://ls-hw.qtfm.cn/live/20500149/64k.m3u8?format=aac>

The following results were observed:

| Test item | Result |
|---|---|
| Retrieve HLS playlist | Successful |
| Detect protocol-relative segment URL | Successful |
| Construct correct segment hostname | Successful |
| Retrieve AAC audio segment | Successful |
| Initialize AAC decoder | Successful |
| Detect ADTS audio format | Successful |
| Detect stereo audio | Successful |
| Audio sample rate | 44,100 Hz |
| Audio bit depth reported | 16 bit |
| Audio buffer begins filling | Successful |
| Audible playback | Successful |

The audio buffer reached approximately 25.4% during the test, and the reported bitrate was approximately 65.5 kbps.

These results confirm that the URL-resolution modification corrected the HLS segment retrieval problem for this station.

## 6. Impact on Other URL Formats

The modification is deliberately limited to URLs beginning with `//`.

The existing library code continues to handle other URL formats:

- Complete absolute URLs such as `https://host.com/segment.aac`.
- Root-relative URLs such as `/audio/segment.aac`.
- Ordinary relative URLs such as `segment.aac`.

No changes were made to the existing handling of these URL formats.

The fix also does not modify the AAC decoder, MP3 decoder, I²S configuration, amplifier interface, or audio buffer implementation.

## 7. Important Maintenance Note

This is a local modification to the installed ESP32-audioI2S library, rather than a change to the Internet Radio application code.

When updating or reinstalling the library, the modified `Audio.cpp` file may be overwritten. Keep a separate backup of the modified code and reapply the change if a future library version has not incorporated equivalent protocol-relative URL handling.

The patch should also be revalidated after a library update because the internal URL-resolution implementation may change.

## 8. Separate Issue: Qingting FM MP3 Stream

This HLS modification addresses playlist segment URL resolution only.

It does not resolve the separate connection issue encountered with the following MP3 station:

```http
https://lhttp.qingting.fm/live/4804/64k.mp3
```

That test established TLS successfully, but the audio library closed and retried the web stream before reaching MP3 decoder initialization.

The MP3 issue is therefore separate from the protocol-relative HLS URL problem. The successful HLS fix should be retained regardless of the outcome of the MP3 investigation.

## 9. Conclusion

The original problem was caused by the library's handling of protocol-relative URLs in HLS playlists.

A small and targeted modification to `Audio::accomplish_m3u8_url()` now converts these URLs into complete URLs by retaining the playlist protocol and using the segment's specified hostname.

Testing confirmed successful AAC segment retrieval, decoder initialization, and audio playback.

This modification is a verified fix for the tested Qingting FM HLS station and should be retained in the ESP32-S3 Internet Radio project.
