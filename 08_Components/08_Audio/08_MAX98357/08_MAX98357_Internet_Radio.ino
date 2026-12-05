#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <vector>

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
  // CASE 2: Search by name OR genre/tag.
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


    // Continue only if both API requests succeeded.
    if (!nameOK || !tagOK) {
      Serial.println("Station search incomplete: one API request failed.");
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

  Serial.println("\n========== INTERNET RADIO ==========");
  Serial.println("c       - Display all countries");
  Serial.println("c 1     - Display countries in Asia");
  Serial.println("c 2     - Display countries in Europe");
  Serial.println("c 3     - Display countries in Africa");
  Serial.println("c 4     - Display countries in North America");
  Serial.println("c 5     - Display countries in South America");
  Serial.println("c 6     - Display countries in Oceania");
  Serial.println("s <n>   - Select country number");
  Serial.println("f <keyword> - Search station name, genre or tags");
  Serial.println("n       - Next station page");
  Serial.println("b       - Previous station page");
  Serial.println("?       - Help");
  Serial.println("====================================");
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

    case '?':
      printHelp();
      break;

    default:
      Serial.println("Unknown command. Enter ? for help.");
      break;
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

  printHelp();
}

// =====================================================
// Main loop
// =====================================================

void loop() {

  if (Serial.available()) {

    String command = Serial.readStringUntil('\n');

    processCommand(command);
  }
}