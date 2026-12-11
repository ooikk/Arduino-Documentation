#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <vector>

#include "Audio.h"
#include "Station.h"
#include "FavouriteManager.h"
#include "RadioBrowser.h"
#include "OnlineRadios.h"


FavouriteManager favourites;
RadioBrowser radioBrowser;
OnlineRadios onlineRadios;

enum RadioProvider {
  PROVIDER_RADIO_BROWSER,
  PROVIDER_ONLINE_RADIOS
};

RadioProvider activeProvider = PROVIDER_RADIO_BROWSER;


// =====================================================
// WiFi configuration
// =====================================================

const char* WIFI_SSID = "Nightingale_IoT";
const char* WIFI_PASSWORD = "1122334455";



// Wi-Fi connection status
volatile bool wifiConnected = false;
volatile bool wifiDisconnectedEvent = false;
volatile bool wifiGotIPEvent = false;

// Reconnection control
unsigned long nextWiFiReconnectTime = 0;

unsigned long wifiRetryDelay = 1000;  // Start with 1 second

const unsigned long WIFI_RETRY_MAX = 30000;  // Maximum 30 seconds



// =====================================================
// Application configuration
// =====================================================

#define MAX_COUNTRIES 250
#define MAX_ONLINE_COUNTRIES 250

#define STATIONS_PER_PAGE 15


/**  moved to Station.h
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

*/

RadioCountry countries[MAX_COUNTRIES];
int countryCount = 0;

OnlineRadioCountry onlineCountries[MAX_ONLINE_COUNTRIES];
int onlineCountryCount = 0;

Station stations[STATIONS_PER_PAGE];
int stationCount = 0;

String selectedCountry = "";
String selectedCountryCode = "";
String stationNameFilter = "";

int currentOffset = 0;
int selectedCountryTotalStations = 0;
bool hasNextPage = false;

int displayedCountryIndices[MAX_COUNTRIES];
int displayedCountryCount = 0;

int onlineDisplayedCountryIndices[MAX_ONLINE_COUNTRIES];
int onlineDisplayedCountryCount = 0;

int getCountryContinent(const String& countryCode);

// Save for WiFi recovery
String currentStationURL = "";

// =====================================================
// Audio player
// =====================================================

#define I2S_BCLK 5
#define I2S_LRC 6
#define I2S_DOUT 4



Audio audio;

int currentStationIndex = -1;
int audioVolume = 17;

bool isPlaying = false;

void audioInfo(Audio::msg_t m) {
  Serial.printf("[AUDIO] %s: %s\n", m.s, m.msg);
}

/*
void testOnlineRadiosCountries() {

  std::vector<OnlineRadioCountry> result;

  if (!onlineRadios.getCountries(result)) {
    Serial.println("[TEST] Failed to retrieve OnlineRadios countries.");
    return;
  }

  Serial.println("\n========== ONLINERADIOS COUNTRIES ==========");

  for (int i = 0; i < result.size(); i++) {

    Serial.printf("%3d. %-30s [%s] Stations: %d\n",
                  i + 1,
                  result[i].name.c_str(),
                  result[i].countryCode.c_str(),
                  result[i].stationCount);
  }

  Serial.printf("\nTotal countries: %d\n", result.size());
  Serial.println("============================================");
}

*/

void toggleRadioProvider() {

  if (activeProvider == PROVIDER_RADIO_BROWSER) {
    activeProvider = PROVIDER_ONLINE_RADIOS;
  } else {
    activeProvider = PROVIDER_RADIO_BROWSER;
  }

  // Reset country and station browsing state.
  selectedCountry = "";
  selectedCountryCode = "";
  stationNameFilter = "";

  currentOffset = 0;
  selectedCountryTotalStations = 0;
  hasNextPage = false;

  stationCount = 0;

  // Require a fresh country listing for the new provider.
  displayedCountryCount = 0;
  onlineDisplayedCountryCount = 0;

  Serial.print("\nProvider switched to: ");

  if (activeProvider == PROVIDER_RADIO_BROWSER) {
    Serial.println("Radio Browser");
  } else {
    Serial.println("OnlineRadios");
  }

  Serial.println("Enter c to list countries.");
}

// =====================================================
// Resolve HTTP redirect before audio playback
// =====================================================


String resolveStreamURL(const String& originalURL) {

  WiFiClientSecure tlsClient;
  tlsClient.useBuiltinCACertBundle();

  HTTPClient http;

  // Capture the Location response header.
  const char* headerKeys[] = { "Location" };
  http.collectHeaders(headerKeys, 1);

  // Handle redirects manually.
  http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);

  http.setConnectTimeout(10000);
  http.setTimeout(10000);

  Serial.println("\n[REDIRECT] Resolving stream URL:");
  Serial.println(originalURL);

  if (!http.begin(tlsClient, originalURL)) {
    Serial.println("[REDIRECT] HTTP begin failed");
    return "";
  }

  int httpCode = http.GET();

  Serial.printf("[REDIRECT] HTTP response: %d\n", httpCode);

  String finalURL = "";

  if (httpCode == HTTP_CODE_OK) {

    // No redirect. Use the original URL.
    finalURL = originalURL;

    Serial.println("[REDIRECT] No redirect. Using original URL.");

  } else if (
    httpCode == HTTP_CODE_MOVED_PERMANENTLY || httpCode == HTTP_CODE_FOUND || httpCode == HTTP_CODE_SEE_OTHER || httpCode == HTTP_CODE_TEMPORARY_REDIRECT || httpCode == HTTP_CODE_PERMANENT_REDIRECT) {

    // Read the redirect destination.
    finalURL = http.header("Location");

    if (finalURL.length() > 0) {

      // Handle relative Location URLs.
      if (finalURL.startsWith("/")) {

        String baseURL = originalURL;
        int schemeEnd = baseURL.indexOf("://");

        if (schemeEnd >= 0) {
          int hostEnd = baseURL.indexOf("/", schemeEnd + 3);

          if (hostEnd >= 0) {
            baseURL = baseURL.substring(0, hostEnd);
          }
        }

        finalURL = baseURL + finalURL;
      }

      Serial.println("[REDIRECT] Location found:");
      Serial.println(finalURL);

    } else {

      Serial.println("[REDIRECT] Location header missing");
      finalURL = "";
    }

  } else {

    // Any other response is treated as a resolution failure.
    Serial.printf("[REDIRECT] Resolution failed. HTTP code: %d\n",
                  httpCode);

    finalURL = "";
  }

  http.end();
  tlsClient.stop();

  return finalURL;
}




void playStation(int number) {

  int index = number - currentOffset - 1;

  if (index < 0 || index >= stationCount) {
    Serial.println("Invalid station number.");
    return;
  }

  Station& station = stations[index];

  if (station.streamURL.length() == 0) {
    Serial.println("Station has no valid stream URL.");
    return;
  }

  Serial.printf("\nPlaying station: %s\n",
                station.name.c_str());

  Serial.printf("Original stream URL: %s\n",
                station.streamURL.c_str());

  // Stop previous stream.
  audio.stopSong();

  currentStationIndex = index;

  // Preserve the original URL for fallback.
  String originalURL = station.streamURL;

  // Upgrade HTTP to HTTPS for redirect detection.
  String requestURL = originalURL;

  if (requestURL.startsWith("http://")) {
    requestURL = "https://" + requestURL.substring(7);
  }

  Serial.println("[RADIO] URL submitted for redirect resolution:");
  Serial.println(requestURL);

  // Attempt to resolve the redirect.
  String resolvedURL = resolveStreamURL(requestURL);

  // Select the URL for playback.
  String playbackURL;

  if (resolvedURL.length() > 0) {

    playbackURL = resolvedURL;

    Serial.println("[RADIO] Redirect resolved successfully.");

  } else {

    // Redirect resolution failed.
    // Revert to the original station URL.
    playbackURL = originalURL;

    Serial.println("[RADIO] Redirect resolution failed.");
    Serial.println("[RADIO] Falling back to original station URL.");
  }

  Serial.println("[RADIO] Final playback URL:");
  Serial.println(playbackURL);

  // Save the URL for Wi-Fi recovery.
  currentStationURL = playbackURL;


// kkooi
Serial.println("[DEBUG] About to call connecttohost()");
// kkooi

  // Connect to the selected stream URL.
  bool result = audio.connecttohost(
    playbackURL.c_str());

// kkooi
Serial.printf("[DEBUG] connecttohost() returned: %s\n",
              result ? "true" : "false");
// kkooi

  if (result) {

    isPlaying = true;

    audio.setVolume(audioVolume);

    Serial.println("[AUDIO] Connection initiated.");

  } else {

    isPlaying = false;

    Serial.println("[AUDIO] Unable to initiate audio connection.");
  }
}

void playFavourite(int number) {

  int index = number - 1;

  Station favourite;

  if (number < 1 || !favourites.get(index, favourite)) {
    Serial.println("[FAV] Invalid favourite number.");
    return;
  }

  // Temporarily place the favourite in stations[0].
  stations[0] = favourite;

  // Configure the existing playback function to select stations[0].
  int savedOffset = currentOffset;
  int savedStationCount = stationCount;

  currentOffset = 0;
  stationCount = 1;

  // Reuse the original playback implementation.
  playStation(1);

  // Restore the Radio Browser pagination state.
  currentOffset = savedOffset;
  stationCount = savedStationCount;
}



// =====================================================
// Retrieve country list
// =====================================================

// =====================================================
// Retrieve and display OnlineRadios countries
// =====================================================

void listOnlineRadioCountries(int continent = 0) {

  // Reset previous country selection and pagination.
  selectedCountry = "";
  selectedCountryCode = "";
  currentOffset = 0;
  stationNameFilter = "";

  selectedCountryTotalStations = 0;
  hasNextPage = false;

  stationCount = 0;

  onlineCountryCount = 0;
  onlineDisplayedCountryCount = 0;

  std::vector<OnlineRadioCountry> result;

  if (!onlineRadios.getCountries(result)) {
    Serial.println("[OnlineRadios] Unable to retrieve countries.");
    return;
  }

  // Copy provider results into the application array.
  for (const OnlineRadioCountry& country : result) {

    if (onlineCountryCount >= MAX_ONLINE_COUNTRIES) {
      break;
    }

    onlineCountries[onlineCountryCount] = country;
    onlineCountryCount++;
  }

  Serial.println("\n========== ONLINERADIOS COUNTRIES ==========");

  for (int i = 0; i < onlineCountryCount; i++) {

    if (continent == 0 || radioBrowser.getCountryContinent(onlineCountries[i].countryCode) == continent) {

      onlineDisplayedCountryIndices[onlineDisplayedCountryCount] = i;
      onlineDisplayedCountryCount++;

      Serial.printf("%3d. %-30s [%s] Stations: %d\n",
                    onlineDisplayedCountryCount,
                    onlineCountries[i].name.c_str(),
                    onlineCountries[i].countryCode.c_str(),
                    onlineCountries[i].stationCount);
    }
  }

  Serial.printf("\nCountries displayed: %d\n",
                onlineDisplayedCountryCount);

  Serial.println("============================================");
  Serial.println("Enter: s <number> to select a country");
}


void listCountries(int continent = 0) {

  // Reset previous country selection and pagination.
  selectedCountry = "";
  selectedCountryCode = "";
  currentOffset = 0;
  stationNameFilter = "";

  selectedCountryTotalStations = 0;
  hasNextPage = false;

  countryCount = 0;
  stationCount = 0;
  displayedCountryCount = 0;

  std::vector<RadioCountry> result;

  if (!radioBrowser.getCountries(result)) {
    Serial.println("Unable to retrieve countries.");
    return;
  }

  // Copy provider results into the existing application array.
  for (const RadioCountry& country : result) {

    if (countryCount >= MAX_COUNTRIES) {
      break;
    }

    countries[countryCount] = country;
    countryCount++;
  }

  Serial.printf("\nCountries retrieved: %d\n", countryCount);

  Serial.println("\n========== COUNTRY LIST ==========");

  for (int i = 0; i < countryCount; i++) {

    if (continent == 0 || radioBrowser.getCountryContinent(countries[i].countryCode) == continent) {

      displayedCountryIndices[displayedCountryCount] = i;
      displayedCountryCount++;

      Serial.printf("%3d. %-30s [%s] Stations: %d\n",
                    displayedCountryCount,
                    countries[i].name.c_str(),
                    countries[i].countryCode.c_str(),
                    countries[i].stationCount);
    }
  }

  Serial.printf("\nCountries displayed: %d\n",
                displayedCountryCount);

  Serial.println("\nEnter: s <number> to select a country");
}

// =====================================================
// Retrieve stations for selected country
// =====================================================



void listStations() {

  stationCount = 0;
  hasNextPage = false;

  if (selectedCountry.length() == 0) {
    Serial.println("Please select a country first.");
    return;
  }

  if (selectedCountryCode.length() != 2) {
    Serial.println("Invalid ISO country code.");
    return;
  }

  Serial.printf("\nRetrieving stations for %s...\n",
                selectedCountry.c_str());

  if (stationNameFilter.length() > 0) {
    Serial.printf("Station search filter: %s\n",
                  stationNameFilter.c_str());
  }

  // Retrieve the requested page from Radio Browser.
  // Retrieve the requested page from the active provider.
  std::vector<Station> result;

  bool success = false;

  if (activeProvider == PROVIDER_RADIO_BROWSER) {

    success = radioBrowser.getStations(
      selectedCountryCode,
      stationNameFilter,
      currentOffset,
      STATIONS_PER_PAGE,
      result,
      hasNextPage);

  } else {

    success = onlineRadios.getStations(
      selectedCountryCode,
      stationNameFilter,
      currentOffset,
      STATIONS_PER_PAGE,
      result,
      hasNextPage);
  }

  if (!success) {
    Serial.println("Unable to retrieve stations.");
    return;
  }

  // Copy provider results into the existing application array.
  for (const Station& station : result) {

    if (stationCount >= STATIONS_PER_PAGE) {
      break;
    }

    stations[stationCount] = station;
    stationCount++;
  }

  // -----------------------------------------
  // Display stored station records.
  // -----------------------------------------

  Serial.println("\n========== RADIO STATIONS ==========");

  for (int i = 0; i < stationCount; i++) {

    Serial.printf("\n%2d. %s\n",
                  currentOffset + i + 1,
                  stations[i].name.c_str());

    Serial.printf("    Codec: %s | Bitrate: %d kbps\n",
                  stations[i].codec.c_str(),
                  stations[i].bitrate);

    Serial.printf("    Language: %s\n",
                  stations[i].language.c_str());

    Serial.printf("    Genre: %s\n",
                  stations[i].tags.c_str());

    Serial.printf("    Status: %s\n",
                  stations[i].online ? "Online" : "Unknown/Offline");

    Serial.printf("    url: %s\n",
                  stations[i].streamURL.c_str());

    Serial.printf("    Favicon: %s\n",
                  stations[i].favicon.c_str());
  }

  if (stationCount == 0) {
    Serial.println("No stations found.");
  }

  Serial.println("\n====================================");

  Serial.printf("Country: %s | Offset: %d\n",
                selectedCountry.c_str(),
                currentOffset);

  Serial.printf("Stations stored in memory: %d\n",
                stationCount);

  Serial.println("Commands: n = next page, b = previous page");
}


// =====================================================
// Select country
// =====================================================


void selectCountry(int number) {

  if (activeProvider == PROVIDER_RADIO_BROWSER) {

    if (number < 1 || number > displayedCountryCount) {
      Serial.println("Invalid country number.");
      return;
    }

    int index = displayedCountryIndices[number - 1];

    selectedCountry = countries[index].name;
    selectedCountryCode = countries[index].countryCode;
    selectedCountryTotalStations = countries[index].stationCount;

  } else {

    if (number < 1 || number > onlineDisplayedCountryCount) {
      Serial.println("Invalid country number.");
      return;
    }

    int index = onlineDisplayedCountryIndices[number - 1];

    selectedCountry = onlineCountries[index].name;
    selectedCountryCode = onlineCountries[index].countryCode;
    selectedCountryTotalStations = onlineCountries[index].stationCount;
  }

  Serial.printf("\nSelected country: %s [%s]\n",
                selectedCountry.c_str(),
                selectedCountryCode.c_str());

  stationNameFilter = "";

  currentOffset = 0;
  hasNextPage = false;

  listStations();
}

// =====================================================
// Serial command processor
// =====================================================

void printHelp() {


  Serial.println();
  Serial.println(F("========== ESP32 Internet Radio =========="));

  //  Serial.println(F("\n[Radio Browser]"));
  Serial.print(F("\nCurrent provider: "));

  if (activeProvider == PROVIDER_RADIO_BROWSER) {
    Serial.println(F("Radio Browser"));
  } else {
    Serial.println(F("OnlineRadios"));
  }
  Serial.println(F("  r                 - Toggle radio provider"));
  Serial.println(F("  c                 - List all countries"));
  Serial.println(F("  c <1-6>           - List countries by continent"));
  Serial.println(F("                    - Asia, Europe, Africa, North America, South America, Oceania"));
  Serial.println(F("  s <n>             - Select country by number"));
  Serial.println(F("  f <keyword>       - Filter name, genre, tags or language"));
  Serial.println(F("  n                 - Next page of stations"));
  Serial.println(F("  b                 - Previous page of stations"));

  Serial.println(F("\n[Audio Playback]"));
  Serial.println(F("  p <n>             - Play station number"));
  Serial.println(F("  t                 - Toggle pause/resume"));
  Serial.println(F("  x                 - Stop playback"));
  Serial.println(F("  +                 - Increase volume"));
  Serial.println(F("  -                 - Decrease volume"));

  Serial.println(F("\n[Favourite Manager commands:]"));
  Serial.println(F("  v add <n>   -> Add station number <n> to favourites"));
  Serial.println(F("  v remove <n> -> Remove favourite number <n>"));
  Serial.println(F("  v count     -> Show favourite count"));
  Serial.println(F("  v get <n>   -> Retrieve favourite by index (1-based)"));
  Serial.println(F("  v list      -> List all favourite stations"));
  Serial.println(F("  v play <n>  -> Play favourite number <n>"));

  Serial.println(F("\n[General]"));
  Serial.println(F("  ?                 - Display this help menu"));

  Serial.println(F("=========================================="));
  Serial.println();
}

bool isValidNumber(const String& input) {

  String value = input;
  value.trim();

  if (value.length() == 0) {
    return false;
  }

  for (int i = 0; i < value.length(); i++) {
    if (!isDigit(value[i])) {
      return false;
    }
  }

  return true;
}

void processCommand(String command) {

  command.trim();

  if (command.length() == 0) {
    return;
  }

  char cmd = tolower(command[0]);

  switch (cmd) {

    case 'v':
      {
        String argument = command.substring(1);
        argument.trim();
        argument.toLowerCase();

        if (argument.startsWith("add")) {
          String numberString = argument.substring(3);
          numberString.trim();

          if (numberString.length() == 0) {
            Serial.println("Usage: v add <station_number>");
            break;
          }

          int number = numberString.toInt();
          int index = number - currentOffset - 1;

          if (index < 0 || index >= stationCount) {
            Serial.println("[FAV] Invalid station number.");
            break;
          }

          if (favourites.add(stations[index])) {
            Serial.printf("[FAV] Added: %s\n",
                          stations[index].name.c_str());
          } else {
            Serial.println("[FAV] Failed to add station.");
          }

        } else if (argument == "count") {
          Serial.printf("[FAV] Total favourites: %d\n",
                        favourites.count());
        } else if (argument.startsWith("get ")) {
          String indexString = argument.substring(4);
          indexString.trim();

          int number = indexString.toInt();
          int index = number - 1;

          Station favourite;
          if (number >= 1 && favourites.get(index, favourite)) {
            Serial.printf("[FAV] %d: %s\n", number,
                          favourite.name.c_str());
            Serial.printf("  URL: %s\n", favourite.streamURL.c_str());
          } else {
            Serial.println("[FAV] Invalid favourite number.");
          }

        } else if (argument == "list") {
          int total = favourites.count();

          if (total == 0) {
            Serial.println(F("[FAV] No favourite stations saved."));
            break;
          }

          Serial.printf("\n[FAV] Favourite Stations (%d):\n", total);
          Serial.println(F("----------------------------------------"));

          for (int i = 0; i < total; i++) {
            Station favourite;

            if (favourites.get(i, favourite)) {
              Serial.printf("%2d. %s\n",
                            i + 1,
                            favourite.name.c_str());

              Serial.printf("    Codec: %s | Bitrate: %d kbps\n",
                            favourite.codec.c_str(),
                            favourite.bitrate);

              Serial.printf("    URL: %s\n",
                            favourite.streamURL.c_str());
              Serial.printf("    Favicon: %s\n",
                            favourite.favicon.c_str());
            } else {
              Serial.printf("%2d. [Failed to retrieve favourite]\n", i + 1);
            }
          }

          Serial.println(F("----------------------------------------"));

        } else if (argument.startsWith("remove ")) {
          String numberString = argument.substring(7);
          numberString.trim();

          int number = numberString.toInt();
          int index = number - 1;

          if (number < 1 || !favourites.remove(index)) {
            Serial.println("[FAV] Invalid favourite number or removal failed.");
          } else {
            Serial.printf("[FAV] Favourite %d removed successfully.\n", number);
          }

        } else if (argument.startsWith("play ")) {

          String numberString = argument.substring(5);
          numberString.trim();

          if (!isValidNumber(numberString)) {
            Serial.println("Usage: v play <favourite number>");
            break;
          }

          int number = numberString.toInt();
          int total = favourites.count();

          if (number < 1 || number > total) {
            Serial.printf("Invalid favourite number. Enter 1-%d.\n", total);
            break;
          }

          playFavourite(number);
        } else {
          Serial.println(F("\n[Favourite Manager commands:]"));
          Serial.println(F("  v add <n>   -> Add station number <n> to favourites"));
          Serial.println(F("  v remove <n> -> Remove favourite number <n>"));
          Serial.println(F("  v count     -> Show favourite count"));
          Serial.println(F("  v get <n>   -> Retrieve favourite by index (0-based)"));
          Serial.println(F("  v list      -> List all favourite stations"));
          Serial.println(F("  v play <n>  -> Play favourite number <n>"));
        }
        break;
      }

    case 'c':
      {

        String argument = command.substring(1);
        argument.trim();

        int continent = 0;

        if (argument.length() > 0) {

          if (!isValidNumber(argument)) {
            Serial.println("Invalid continent. Enter c or c 1-6.");
            break;
          }

          continent = argument.toInt();
        }

        if (continent < 0 || continent > 6) {
          Serial.println("Invalid continent. Enter c or c 1-6.");
          break;
        }
        if (activeProvider == PROVIDER_RADIO_BROWSER) {
          listCountries(continent);
        } else {
          listOnlineRadioCountries(continent);
        }
        //listCountries(continent);
        break;
      }


    case 's':
      {
        String argument = command.substring(1);
        argument.trim();

        if (argument.length() > 3) {
          Serial.println("Invalid country number.");
          break;
        }
        if (!isValidNumber(argument)) {
          Serial.println("Invalid country number. Enter s <number>.");
          break;
        }

        int number = argument.toInt();

        selectCountry(number);
        break;
      }

    case 'n':
      {
        if (selectedCountry.length() == 0) {
          Serial.println("Please select a country first.");
          break;
        }

        if (!hasNextPage) {
          Serial.println("You are already at the last page.");
          break;
        }

        int previousOffset = currentOffset;
        bool previousHasNextPage = hasNextPage;

        currentOffset += STATIONS_PER_PAGE;

        listStations();

        if (stationCount == 0) {
          currentOffset = previousOffset;
          hasNextPage = previousHasNextPage;

          Serial.println("Unable to retrieve next page. Please try again.");
        }

        break;
      }

    case 'b':
      {
        if (selectedCountry.length() == 0) {
          Serial.println("Please select a country first.");
          break;
        }

        if (currentOffset == 0) {
          Serial.println("You are already at the first page.");
          break;
        }

        int previousOffset = currentOffset;
        bool previousHasNextPage = hasNextPage;

        currentOffset -= STATIONS_PER_PAGE;

        listStations();

        if (stationCount == 0) {
          currentOffset = previousOffset;
          hasNextPage = previousHasNextPage;

          Serial.println("Unable to retrieve previous page. Please try again.");
        }

        break;
      }

    case 'f':
      {
        if (selectedCountry.length() == 0) {
          Serial.println("Please select a country first.");
          break;
        }

        stationNameFilter = command.substring(1);
        stationNameFilter.trim();

        currentOffset = 0;

        if (stationNameFilter.length() == 0) {
          Serial.println("Station-name filter cleared.");
        } else {
          Serial.printf("Searching station name: %s\n",
                        stationNameFilter.c_str());
        }

        listStations();
        break;
      }

    // BEGIN: Audio play back command
    case 'p':
      {
        String argument = command.substring(1);
        argument.trim();

        if (!isValidNumber(argument)) {
          Serial.println("Usage: p <station number>");
          break;
        }

        playStation(argument.toInt());
        break;
      }

    case 't':
      {
        audio.pauseResume();
        break;
      }

    case 'x':
      {
        audio.stopSong();
        isPlaying = false;
        currentStationIndex = -1;

        Serial.println("Playback stopped.");
        break;
      }

    case '+':
      {
        if (audioVolume < 21) {
          audioVolume++;
          audio.setVolume(audioVolume);
        }

        Serial.printf("Volume: %d\n", audioVolume);
        break;
      }

    case '-':
      {
        if (audioVolume > 0) {
          audioVolume--;
          audio.setVolume(audioVolume);
        }

        Serial.printf("Volume: %d\n", audioVolume);
        break;
      }

    case 'r':
      toggleRadioProvider();
      break;

      // END: Audio play back commands

    case '?':
      printHelp();
      break;

    default:
      Serial.println("Unknown command. Enter ? for help.");
      break;
  }
}

// =====================================================
// WiFi reconnection helper functions
// =====================================================

void WiFiEvent(WiFiEvent_t event) {

  switch (event) {

    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
      wifiConnected = false;
      wifiDisconnectedEvent = true;
      break;

    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
      wifiConnected = true;
      wifiGotIPEvent = true;
      break;

    default:
      break;
  }
}

void handleWiFiReconnect() {

  // Process Wi-Fi disconnection event
  if (wifiDisconnectedEvent) {
    wifiDisconnectedEvent = false;

    Serial.println();
    Serial.println("[WiFi] Connection lost!");
    Serial.println("[WiFi] Automatic reconnection started...");
  }

  // Process successful connection event
  if (wifiGotIPEvent) {
    wifiGotIPEvent = false;

    Serial.println();
    Serial.println("[WiFi] Reconnected successfully!");
    Serial.print("[WiFi] IP Address: ");
    Serial.println(WiFi.localIP());

    if (isPlaying && currentStationURL.length() > 0) {
      Serial.println("[AUDIO] Reconnecting previous station...");

      audio.connecttohost(currentStationURL.c_str());
      audio.setVolume(audioVolume);
    }


    // Reset retry interval after successful connection
    wifiRetryDelay = 1000;
    nextWiFiReconnectTime = 0;
  }

  // No reconnection needed if Wi-Fi is connected
  if (wifiConnected) {
    return;
  }

  // Wait until the next retry time
  if (millis() < nextWiFiReconnectTime) {
    return;
  }

  Serial.printf("[WiFi] Reconnecting... next retry interval: %lu ms\n",
                wifiRetryDelay);

  // Request Wi-Fi reconnection
  WiFi.reconnect();

  // Schedule next retry
  nextWiFiReconnectTime = millis() + wifiRetryDelay;

  // Exponential backoff, capped at 30 seconds
  wifiRetryDelay *= 2;

  if (wifiRetryDelay > WIFI_RETRY_MAX) {
    wifiRetryDelay = WIFI_RETRY_MAX;
  }
}

// =====================================================
// Setup
// =====================================================

void setup() {

  Serial.begin(115200);
  delay(1000);


  Serial.println("\nESP32-S3 INTERNET RADIO");
  Serial.println("======================");

  if (favourites.begin()) {
    Serial.printf("[FAV] Total favourites: %d\n", favourites.count());
  }

  // Register Wi-Fi event callback
  WiFi.onEvent(WiFiEvent);

  // Disable built-in automatic reconnect.
  // We will manage retry timing ourselves.
  WiFi.setAutoReconnect(false);




  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to WiFi");

  unsigned long startTime = millis();

  while (WiFi.status() != WL_CONNECTED && millis() - startTime < 20000) {

    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi disconnected. Cannot access Radio Browser API.");
    return;
  }

  Serial.println("\nWiFi connected");

  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());


  //testOnlineRadiosCountries();


  // BEGIN: Initialize Audio
  Audio::audio_info_callback = audioInfo;

  audio.setPinout(
    I2S_BCLK,
    I2S_LRC,
    I2S_DOUT);

  audio.setVolume(audioVolume);
  // END: Initialize Audio


  printHelp();
}

// =====================================================
// Main loop
// =====================================================

void loop() {
  static unsigned long lastBufferReport = 0;
  static unsigned long lastBufferFilled = 0;

  handleWiFiReconnect();

  // Audio processing must run continuously
  audio.loop();



  if (Serial.available()) {

    String command = Serial.readStringUntil('\n');

    processCommand(command);
  }

  // Buffer monitoring
  if (isPlaying && millis() - lastBufferReport >= 10000) {

    lastBufferReport = millis();

    unsigned long filled = audio.inBufferFilled();
    size_t total = audio.getInBufferSize();

    unsigned long difference =
      (filled > lastBufferFilled)
        ? (filled - lastBufferFilled)
        : (lastBufferFilled - filled);

    // Print only if buffer changes by at least 10 KB
    if (difference >= 5000)

    {
      lastBufferFilled = filled;

      float percentage = total > 0
                           ? (float)filled / total * 100.0
                           : 0.0;

      Serial.printf("[BUFFER] %.1f%%\n", percentage);

      Serial.printf(
        "[BUFFER] Filled: %lu | Free: %lu | Total: %lu\n",
        filled,
        (unsigned long)audio.inBufferFree(),
        (unsigned long)total);
    }
  }


  //vTaskDelay(1);   // Approximately 1 FreeRTOS tick (1 ms)
}