#include "RadioBrowser.h"

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

namespace {

// Radio Browser API mirrors. Keep the current order and failover behaviour.
const char* const API_HOSTS[] = {
  "de1.api.radio-browser.info",
  "de2.api.radio-browser.info",
  "nl1.api.radio-browser.info"
};

const int API_HOST_COUNT = sizeof(API_HOSTS) / sizeof(API_HOSTS[0]);

}  // namespace

// =====================================================
// URL encoding
// =====================================================

String RadioBrowser::urlEncode(const String& input) const {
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
// Radio Browser API request with mirror failover
// =====================================================

bool RadioBrowser::getApiData(const String& path, JsonDocument& doc) {
  for (int server = 0; server < API_HOST_COUNT; server++) {
    String url = "https://";
    url += API_HOSTS[server];
    url += path;

    Serial.printf("\nConnecting to %s\n", API_HOSTS[server]);

    WiFiClientSecure tlsClient;
    tlsClient.useBuiltinCACertBundle();

    HTTPClient http;
    http.setTimeout(20000);
    http.setConnectTimeout(10000);
    http.setUserAgent("ESP32-S3-Internet-Radio/0.1");
    http.useHTTP10(true);

    if (!http.begin(tlsClient, url)) {
      Serial.println("HTTP begin failed");
      continue;
    }

    int httpCode = http.GET();
    Serial.printf("HTTP response code: %d\n", httpCode);

    if (httpCode == HTTP_CODE_OK) {
      int contentLength = http.getSize();
      Serial.printf("Content-Length: %d bytes\n", contentLength);

      String payload = http.getString();
      Serial.printf("Received: %d bytes\n", payload.length());
      http.end();

      if (payload.length() == 0) {
        Serial.println("Empty HTTP response");
        continue;
      }

      doc.clear();
      DeserializationError error = deserializeJson(doc, payload);

      if (!error) {
        Serial.println("JSON parsing successful");
        return true;
      }

      Serial.print("JSON error: ");
      Serial.println(error.c_str());
      Serial.println("Response beginning:");
      Serial.println(payload.substring(0, min((int)payload.length(), 300)));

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

int RadioBrowser::getCountryContinent(const String& countryCode) const {
  String code = countryCode;
  code.trim();
  code.toUpperCase();

  static const char* const asiaCodes[] = {
    "AF", "AM", "AZ", "BH", "BD", "BT", "BN", "KH", "CN", "GE",
    "HK", "IN", "ID", "IR", "IQ", "IL", "JP", "JO", "KZ", "KW",
    "KG", "LA", "LB", "MO", "MY", "MV", "MN", "MM", "NP", "KP",
    "OM", "PK", "PS", "PH", "QA", "SA", "SG", "KR", "LK", "SY",
    "TW", "TJ", "TH", "TL", "TR", "TM", "AE", "UZ", "VN", "YE"
  };
  for (const char* item : asiaCodes)
    if (code == item) return 1;

  static const char* const europeCodes[] = {
    "AD", "AL", "AT", "AX", "BA", "BE", "BG", "BY", "CH", "CY",
    "CZ", "DE", "DK", "EE", "ES", "FI", "FO", "FR", "GB", "GG",
    "GI", "GR", "HR", "HU", "IE", "IM", "IS", "IT", "JE", "LI",
    "LT", "LU", "LV", "MC", "MD", "ME", "MK", "MT", "NL", "NO",
    "PL", "PT", "RO", "RS", "RU", "SE", "SI", "SK", "SM", "UA",
    "VA", "XK"
  };
  for (const char* item : europeCodes)
    if (code == item) return 2;

  static const char* const africaCodes[] = {
    "AO", "BF", "BI", "BJ", "BW", "CD", "CF", "CG", "CI", "CM",
    "CV", "DJ", "DZ", "EG", "ER", "ET", "GA", "GH", "GM", "GN",
    "GQ", "GW", "KE", "KM", "LR", "LS", "LY", "MA", "MG", "ML",
    "MR", "MU", "MW", "MZ", "NA", "NE", "NG", "RW", "SC", "SD",
    "SN", "SL", "SO", "SS", "ST", "SZ", "TD", "TG", "TN", "TZ",
    "UG", "ZA", "ZM", "ZW"
  };
  for (const char* item : africaCodes)
    if (code == item) return 3;

  static const char* const northAmericaCodes[] = {
    "AG", "AI", "AW", "BB", "BL", "BM", "BQ", "BS", "BZ", "CA",
    "CR", "CU", "CW", "DM", "DO", "GD", "GL", "GP", "GT", "HN",
    "HT", "JM", "KN", "KY", "LC", "MF", "MQ", "MS", "MX", "NI",
    "PA", "PM", "PR", "SV", "SX", "TC", "TT", "US", "VC", "VG", "VI"
  };
  for (const char* item : northAmericaCodes)
    if (code == item) return 4;

  static const char* const southAmericaCodes[] = {
    "AR", "BO", "BR", "CL", "CO", "EC", "FK", "GF", "GY", "PE",
    "PY", "SR", "UY", "VE"
  };
  for (const char* item : southAmericaCodes)
    if (code == item) return 5;

  static const char* const oceaniaCodes[] = {
    "AS", "AU", "CC", "CK", "CX", "FJ", "FM", "GU", "HM", "KI",
    "MH", "MP", "NC", "NF", "NR", "NU", "NZ", "PF", "PG", "PW",
    "SB", "TK", "TO", "TV", "UM", "VU", "WF", "WS"
  };
  for (const char* item : oceaniaCodes)
    if (code == item) return 6;

  return 0;
}

// =====================================================
// Retrieve and parse countries
// =====================================================

bool RadioBrowser::getCountries(std::vector<RadioCountry>& result) {
  result.clear();
  Serial.println("\nRetrieving country list...");

  JsonDocument doc;
  const String path =
    "/json/countries?order=name&hidebroken=true&limit=250&offset=0";

  if (!getApiData(path, doc)) return false;

  JsonArray array = doc.as<JsonArray>();
  if (array.isNull()) {
    Serial.println("Invalid country API response: expected JSON array.");
    return false;
  }

  for (JsonObject item : array) {
    if ((int)result.size() >= MAX_COUNTRIES) break;

    RadioCountry country;
    country.name = item["name"] | "";
    country.countryCode = item["iso_3166_1"] | "";
    country.stationCount = item["stationcount"] | 0;

    country.name.trim();
    country.countryCode.trim();

    if (country.name.length() == 0 || country.countryCode.length() != 2) {
      continue;
    }

    result.push_back(country);
  }

  return true;
}

// =====================================================
// Retrieve, combine, deduplicate and paginate stations
// =====================================================

bool RadioBrowser::getStations(const String& countryCode,
                               const String& filter,
                               int offset,
                               int pageSize,
                               std::vector<Station>& result,
                               bool& hasNextPage) {
  result.clear();
  hasNextPage = false;

  if (countryCode.length() != 2 || offset < 0 || pageSize <= 0) {
    Serial.println("Invalid country code or pagination parameters.");
    return false;
  }

  std::vector<Station> combinedStations;

  auto fetchStations = [&](const String& path) -> bool {
    JsonDocument doc;
    if (!getApiData(path, doc)) return false;

    JsonArray array = doc.as<JsonArray>();
    if (array.isNull()) {
      Serial.println("Invalid station API response: expected JSON array.");
      return false;
    }

    for (JsonObject item : array) {
      Station current;
      current.stationUUID = item["stationuuid"] | "";
      current.name = item["name"] | "Unknown";
      current.streamURL = item["url_resolved"] | "";
      if (current.streamURL.length() == 0) {
        current.streamURL = item["url"] | "";
      }
      current.favicon = item["favicon"] | "";
      current.codec = item["codec"] | "Unknown";
      current.language = item["language"] | "";
      current.tags = item["tags"] | "";
      current.bitrate = item["bitrate"] | 0;
      current.online = (item["lastcheckok"] | 0) == 1;

      if (current.stationUUID.length() == 0) continue;

      bool duplicate = false;
      for (const Station& existing : combinedStations) {
        if (existing.stationUUID == current.stationUUID) {
          duplicate = true;
          break;
        }
      }
      if (!duplicate) combinedStations.push_back(current);
    }

    return true;
  };

  if (filter.length() == 0) {
    String path = "/json/stations/search?countrycode=";
    path += countryCode;
    path += "&hidebroken=true&order=votes&reverse=true";
    path += "&limit=" + String(pageSize + 1);
    path += "&offset=" + String(offset);

    if (!fetchStations(path)) return false;

  } else {
    int fetchLimit = offset + pageSize + 1;

    String namePath = "/json/stations/search?countrycode=";
    namePath += countryCode;
    namePath += "&name=" + urlEncode(filter);
    namePath += "&hidebroken=true&order=votes&reverse=true";
    namePath += "&limit=" + String(fetchLimit) + "&offset=0";
    Serial.println("Searching station names...");
    bool nameOK = fetchStations(namePath);

    String tagPath = "/json/stations/search?countrycode=";
    tagPath += countryCode;
    tagPath += "&tag=" + urlEncode(filter);
    tagPath += "&hidebroken=true&order=votes&reverse=true";
    tagPath += "&limit=" + String(fetchLimit) + "&offset=0";
    Serial.println("Searching station genres/tags...");
    bool tagOK = fetchStations(tagPath);

    String languagePath = "/json/stations/search?countrycode=";
    languagePath += countryCode;
    languagePath += "&language=" + urlEncode(filter);
    languagePath += "&hidebroken=true&order=votes&reverse=true";
    languagePath += "&limit=" + String(fetchLimit) + "&offset=0";
    Serial.println("Searching station languages...");
    bool languageOK = fetchStations(languagePath);

    // Preserve the existing all-three-requests-must-succeed behaviour.
    if (!nameOK || !tagOK || !languageOK) {
      Serial.println("Station search incomplete: an API request failed.");
      return false;
    }
  }

  int totalResults = combinedStations.size();
  int startIndex = (filter.length() > 0) ? offset : 0;

  for (int i = startIndex;
       i < totalResults && (int)result.size() < pageSize;
       i++) {
    result.push_back(combinedStations[i]);
  }

  if (filter.length() > 0) {
    hasNextPage = totalResults > (offset + pageSize);
  } else {
    hasNextPage = totalResults > pageSize;
  }

  return true;
}
