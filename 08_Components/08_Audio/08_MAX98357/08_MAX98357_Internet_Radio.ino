#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <vector>
#include "Audio.h"
#include "Station.h"


#include "FavouriteManager.h"

FavouriteManager favourites;

// =====================================================
// WiFi configuration
// =====================================================

const char* WIFI_SSID = "Nightingale_IoT";
const char* WIFI_PASSWORD = "1122334455";

// Radio Browser API mirrors.
// Additional mirrors can be added as required.
const char* API_HOSTS[] = {
  "de1.api.radio-browser.info",
  "de2.api.radio-browser.info",
  "nl1.api.radio-browser.info"
};

const int API_HOST_COUNT =
  sizeof(API_HOSTS) / sizeof(API_HOSTS[0]);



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
#define STATIONS_PER_PAGE 15

struct Country {
  String name;
  String countryCode;
  int stationCount;
};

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

Country countries[MAX_COUNTRIES];
int countryCount = 0;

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

  // Connect to the selected stream URL.
  bool result = audio.connecttohost(
    playbackURL.c_str());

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
// URL encoding
// =====================================================

String urlEncode(const String& input) {
  String encoded = "";

  const char hex[] = "0123456789ABCDEF";

  for (size_t i = 0; i < input.length(); i++) {
    uint8_t c = (uint8_t)input[i];

    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') {
      encoded += (char)c;
    } else {
      encoded += '%';
      encoded += hex[c >> 4];
      encoded += hex[c & 0x0F];
    }
  }

  return encoded;
}

// =====================================================
// Radio Browser API request
// =====================================================


bool getApiData(const String& path, JsonDocument& doc) {

  for (int server = 0; server < API_HOST_COUNT; server++) {

    String url = "https://";
    url += API_HOSTS[server];
    url += path;

    Serial.printf("\nConnecting to %s\n",
                  API_HOSTS[server]);

    WiFiClientSecure tlsClient;
    tlsClient.useBuiltinCACertBundle();

    HTTPClient http;

    http.setTimeout(20000);
    http.setConnectTimeout(10000);
    http.setUserAgent("ESP32-S3-Internet-Radio/0.1");

    // Use HTTP/1.0 to avoid chunked-transfer
    // complications when parsing the response.
    http.useHTTP10(true);

    if (!http.begin(tlsClient, url)) {
      Serial.println("HTTP begin failed");
      continue;
    }

    int httpCode = http.GET();


    Serial.printf("HTTP response code: %d\n", httpCode);

    if (httpCode == HTTP_CODE_OK) {

      int contentLength = http.getSize();

      Serial.printf("Content-Length: %d bytes\n",
                    contentLength);

      // Read the complete HTTP response body first.
      String payload = http.getString();

      Serial.printf("Received: %d bytes\n",
                    payload.length());

      http.end();

      if (payload.length() == 0) {
        Serial.println("Empty HTTP response");
        continue;
      }

      doc.clear();

      // Parse the complete response from memory.
      DeserializationError error =
        deserializeJson(doc, payload);

      if (!error) {
        Serial.println("JSON parsing successful");
        return true;
      }

      Serial.print("JSON error: ");
      Serial.println(error.c_str());

      Serial.println("Response beginning:");

      Serial.println(payload.substring(
        0, min((int)payload.length(), 300)));

      Serial.println("Response ending:");

      int start = max(0, (int)payload.length() - 150);
      Serial.println(payload.substring(start));

    } else {

      Serial.printf("HTTP request failed: %s\n",
                    http.errorToString(httpCode).c_str());

      http.end();
    }
  }

  Serial.println("All API servers failed.");
  return false;
}


// =====================================================
// Country ISO code to continent mapping
// =====================================================

int getCountryContinent(const String& countryCode) {

  String code = countryCode;
  code.trim();
  code.toUpperCase();

  // -----------------------------------------
  // Asia = 1
  // -----------------------------------------

  static const char* const asiaCodes[] = {
    "AF", "AM", "AZ", "BH", "BD", "BT", "BN",
    "KH", "CN", "GE", "HK", "IN", "ID", "IR",
    "IQ", "IL", "JP", "JO", "KZ", "KW", "KG",
    "LA", "LB", "MO", "MY", "MV", "MN", "MM",
    "NP", "KP", "OM", "PK", "PS", "PH", "QA",
    "SA", "SG", "KR", "LK", "SY", "TW", "TJ",
    "TH", "TL", "TR", "TM", "AE", "UZ", "VN",
    "YE"
  };

  for (const char* item : asiaCodes) {
    if (code == item) return 1;
  }

  // -----------------------------------------
  // Europe = 2
  // -----------------------------------------

  static const char* const europeCodes[] = {
    "AD", "AL", "AT", "AX", "BA", "BE", "BG",
    "BY", "CH", "CY", "CZ", "DE", "DK", "EE",
    "ES", "FI", "FO", "FR", "GB", "GG", "GI",
    "GR", "HR", "HU", "IE", "IM", "IS", "IT",
    "JE", "LI", "LT", "LU", "LV", "MC", "MD",
    "ME", "MK", "MT", "NL", "NO", "PL", "PT",
    "RO", "RS", "RU", "SE", "SI", "SK", "SM",
    "UA", "VA", "XK"
  };

  for (const char* item : europeCodes) {
    if (code == item) return 2;
  }

  // -----------------------------------------
  // Africa = 3
  // -----------------------------------------

  static const char* const africaCodes[] = {
    "AO", "BF", "BI", "BJ", "BW", "CD", "CF",
    "CG", "CI", "CM", "CV", "DJ", "DZ", "EG",
    "ER", "ET", "GA", "GH", "GM", "GN", "GQ",
    "GW", "KE", "KM", "LR", "LS", "LY", "MA",
    "MG", "ML", "MR", "MU", "MW", "MZ", "NA",
    "NE", "NG", "RW", "SC", "SD", "SN", "SL",
    "SO", "SS", "ST", "SZ", "TD", "TG", "TN",
    "TZ", "UG", "ZA", "ZM", "ZW"
  };

  for (const char* item : africaCodes) {
    if (code == item) return 3;
  }

  // -----------------------------------------
  // North America = 4
  // Includes Central America and the Caribbean
  // -----------------------------------------

  static const char* const northAmericaCodes[] = {
    "AG", "AI", "AW", "BB", "BL", "BM", "BQ",
    "BS", "BZ", "CA", "CR", "CU", "CW", "DM",
    "DO", "GD", "GL", "GP", "GT", "HN", "HT",
    "JM", "KN", "KY", "LC", "MF", "MQ", "MS",
    "MX", "NI", "PA", "PM", "PR", "SV", "SX",
    "TC", "TT", "US", "VC", "VG", "VI"
  };

  for (const char* item : northAmericaCodes) {
    if (code == item) return 4;
  }

  // -----------------------------------------
  // South America = 5
  // -----------------------------------------

  static const char* const southAmericaCodes[] = {
    "AR", "BO", "BR", "CL", "CO", "EC", "FK",
    "GF", "GY", "PE", "PY", "SR", "UY", "VE"
  };

  for (const char* item : southAmericaCodes) {
    if (code == item) return 5;
  }

  // -----------------------------------------
  // Oceania = 6
  // -----------------------------------------

  static const char* const oceaniaCodes[] = {
    "AS", "AU", "CC", "CK", "CX", "FJ", "FM",
    "GU", "HM", "KI", "MH", "MP", "NC", "NF",
    "NR", "NU", "NZ", "PF", "PG", "PW", "SB",
    "TK", "TO", "TV", "UM", "VU", "WF", "WS"
  };

  for (const char* item : oceaniaCodes) {
    if (code == item) return 6;
  }

  // Country code not found in our mapping.
  return 0;
}


// =====================================================
// Retrieve country list
// =====================================================

void listCountries(int continent = 0) {

  // Reset previous country selection and pagination.
  selectedCountry = "";
  selectedCountryCode = "";
  currentOffset = 0;
  stationNameFilter = "";

  selectedCountryTotalStations = 0;
  hasNextPage = false;

  // Reset the country list.
  countryCount = 0;
  stationCount = 0;
  displayedCountryCount = 0;

  Serial.println("\nRetrieving country list...");

  JsonDocument doc;

  String path =
    "/json/countries?order=name&hidebroken=true&limit=250&offset=0";

  if (!getApiData(path, doc)) {
    return;
  }

  JsonArray array = doc.as<JsonArray>();

  if (array.isNull()) {
    Serial.println("Invalid country API response: expected JSON array.");
    return;
  }
  countryCount = 0;

  for (JsonObject item : array) {

    if (countryCount >= MAX_COUNTRIES) {
      break;
    }

    String name = item["name"] | "";
    String code = item["iso_3166_1"] | "";

    name.trim();
    code.trim();

    if (name.length() == 0 || code.length() != 2) {
      continue;
    }

    countries[countryCount].name = name;
    countries[countryCount].countryCode = code;

    countries[countryCount].stationCount =
      item["stationcount"] | 0;

    countryCount++;
  }

  Serial.printf("\nCountries retrieved: %d\n",
                countryCount);

  Serial.println("\n========== COUNTRY LIST ==========");

  // Display all countries or filter by continent.
  for (int i = 0; i < countryCount; i++) {

    if (continent == 0 || getCountryContinent(countries[i].countryCode) == continent) {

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

  // Clear previous station records.
  stationCount = 0;
  hasNextPage = false;

  if (selectedCountry.length() == 0) {
    Serial.println("Please select a country first.");
    return;
  }

  // Validate ISO country code.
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

  // Temporary storage for combined search results.
  std::vector<Station> combinedStations;

  // -----------------------------------------
  // Helper lambda to retrieve and parse JSON.
  // -----------------------------------------

  auto fetchStations = [&](const String& path) -> bool {
    JsonDocument doc;

    if (!getApiData(path, doc)) {
      return false;
    }

    JsonArray array = doc.as<JsonArray>();
    if (array.isNull()) {
      Serial.println("Invalid station API response: expected JSON array.");
      return false;
    }
    for (JsonObject station : array) {

      Station current;

      current.stationUUID =
        station["stationuuid"] | "";

      current.name =
        station["name"] | "Unknown";

      current.streamURL =
        station["url_resolved"] | "";

      // Fallback to original URL if resolved URL is empty.
      if (current.streamURL.length() == 0) {
        current.streamURL =
          station["url"] | "";
      }

      current.codec =
        station["codec"] | "Unknown";

      current.language =
        station["language"] | "";

      current.tags =
        station["tags"] | "";

      current.bitrate =
        station["bitrate"] | 0;

      current.online =
        (station["lastcheckok"] | 0) == 1;

      // Ignore records without a UUID.
      if (current.stationUUID.length() == 0) {
        continue;
      }

      // Check whether this station already exists.
      bool duplicate = false;

      for (const Station& existing : combinedStations) {

        if (existing.stationUUID == current.stationUUID) {
          duplicate = true;
          break;
        }
      }

      // Add only unique stations.
      if (!duplicate) {
        combinedStations.push_back(current);
      }
    }

    return true;
  };


  // -----------------------------------------
  // CASE 1: No search filter.
  // Use the original single API request.
  // -----------------------------------------

  if (stationNameFilter.length() == 0) {

    String path = "/json/stations/search?countrycode=";
    path += selectedCountryCode;

    path += "&hidebroken=true";
    path += "&order=votes&reverse=true";
    path += "&limit=" + String(STATIONS_PER_PAGE + 1);
    path += "&offset=" + String(currentOffset);

    if (!fetchStations(path)) {
      return;
    }

  }

  // -----------------------------------------
  // CASE 2: Search by name OR genre/tag OR language.
  // -----------------------------------------

  else {

    // Fetch enough records for the requested page.
    int fetchLimit = currentOffset + STATIONS_PER_PAGE + 1;

    // API call 1: Search station name.
    String namePath = "/json/stations/search?countrycode=";
    namePath += selectedCountryCode;

    namePath += "&name=";
    namePath += urlEncode(stationNameFilter);

    namePath += "&hidebroken=true";
    namePath += "&order=votes&reverse=true";
    namePath += "&limit=" + String(fetchLimit);
    namePath += "&offset=0";

    Serial.println("Searching station names...");

    bool nameOK = fetchStations(namePath);


    // API call 2: Search genre and tags.
    String tagPath = "/json/stations/search?countrycode=";
    tagPath += selectedCountryCode;

    tagPath += "&tag=";
    tagPath += urlEncode(stationNameFilter);

    tagPath += "&hidebroken=true";
    tagPath += "&order=votes&reverse=true";
    tagPath += "&limit=" + String(fetchLimit);
    tagPath += "&offset=0";

    Serial.println("Searching station genres/tags...");

    bool tagOK = fetchStations(tagPath);


    // API call 3: Search station language.
    String languagePath = "/json/stations/search?countrycode=";
    languagePath += selectedCountryCode;

    languagePath += "&language=";
    languagePath += urlEncode(stationNameFilter);

    languagePath += "&hidebroken=true";
    languagePath += "&order=votes&reverse=true";
    languagePath += "&limit=" + String(fetchLimit);
    languagePath += "&offset=0";

    Serial.println("Searching station languages...");

    bool languageOK = fetchStations(languagePath);


    // Continue only if all three API requests succeeded.
    if (!nameOK || !tagOK || !languageOK) {
      Serial.println("Station search incomplete: an API request failed.");
      return;
    }
  }



  // -----------------------------------------
  // Copy combined results into stations[].
  // -----------------------------------------

  int totalResults = combinedStations.size();

  // For normal listing, the API has already applied
  // currentOffset. Therefore, start at index 0.
  //
  // For filtered searches, both API requests start
  // at offset 0. Therefore, skip currentOffset here.

  int startIndex = 0;

  if (stationNameFilter.length() > 0) {
    startIndex = currentOffset;
  }

  if (startIndex < totalResults) {

    for (int i = startIndex;
         i < totalResults && stationCount < STATIONS_PER_PAGE;
         i++) {

      stations[stationCount] = combinedStations[i];
      stationCount++;
    }
  }


  // Determine whether another page is available.

  if (stationNameFilter.length() > 0) {

    // Filtered search:
    // combinedStations contains results from both API requests.
    hasNextPage =
      totalResults > (currentOffset + STATIONS_PER_PAGE);

  } else {

    // Normal listing:
    // API returns 16 records, but only 15 are displayed.
    hasNextPage =
      totalResults > STATIONS_PER_PAGE;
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

  if (number < 1 || number > displayedCountryCount) {
    Serial.println("Invalid country number.");
    return;
  }

  int index = displayedCountryIndices[number - 1];

  // Save total station count for the selected country.
  selectedCountry = countries[index].name;
  selectedCountryCode = countries[index].countryCode;

  stationNameFilter = "";

  selectedCountryTotalStations = countries[index].stationCount;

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

  Serial.println(F("\n[Radio Browser]"));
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
  Serial.println(F("  v get <n>   -> Retrieve favourite by index (0-based)"));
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

        listCountries(continent);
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