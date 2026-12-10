#include "OnlineRadios.h"

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

namespace {
const char* const API_BASE_URL = "https://www.onlineradios.app/api/v1";
const char* const API_HOST = "www.onlineradios.app";
}

String OnlineRadios::urlEncode(const String& input) const {
  String encoded;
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

String OnlineRadios::getStringField(JsonObjectConst item,
                                    const char* first,
                                    const char* second) const {
  if (!item[first].isNull()) {
    return item[first].as<String>();
  }

  if (second && !item[second].isNull()) {
    return item[second].as<String>();
  }

  return "";
}

bool OnlineRadios::getApiData(const String& path, JsonDocument& doc) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[OnlineRadios] Wi-Fi is not connected.");
    return false;
  }

  String url = String(API_BASE_URL) + path;

  Serial.printf("\n[OnlineRadios] Connecting to %s\n", API_HOST);
  Serial.printf("[OnlineRadios] GET %s\n", path.c_str());

  WiFiClientSecure tlsClient;
  tlsClient.useBuiltinCACertBundle();

  HTTPClient http;
  http.setTimeout(20000);
  http.setConnectTimeout(10000);
  http.setUserAgent("ESP32-S3-Internet-Radio/0.1");

  if (!http.begin(tlsClient, url)) {
    Serial.println("[OnlineRadios] HTTP begin failed.");
    return false;
  }

  int httpCode = http.GET();
  Serial.printf("[OnlineRadios] HTTP response code: %d\n", httpCode);

  if (httpCode != HTTP_CODE_OK) {
    Serial.printf("[OnlineRadios] Request failed: %s\n",
                  http.errorToString(httpCode).c_str());
    String payload = http.getString();
    if (payload.length() > 0) {
      Serial.println(payload.substring(0, min((int)payload.length(), 300)));
    }
    http.end();
    return false;
  }

  String payload = http.getString();
  http.end();

  Serial.printf("[OnlineRadios] Received: %u bytes\n",
                (unsigned int)payload.length());

  if (payload.length() == 0) {
    Serial.println("[OnlineRadios] Empty HTTP response.");
    return false;
  }

  doc.clear();
  DeserializationError error = deserializeJson(doc, payload);

  if (error) {
    Serial.printf("[OnlineRadios] JSON parsing failed: %s\n",
                  error.c_str());
    Serial.println(payload.substring(0, min((int)payload.length(), 300)));
    return false;
  }

  Serial.println("[OnlineRadios] JSON parsing successful.");
  return true;
}

bool OnlineRadios::getCountries(std::vector<OnlineRadioCountry>& result) {
  result.clear();

  JsonDocument doc;
  if (!getApiData("/countries", doc)) {
    return false;
  }

  // The endpoint normally returns a countries array. Accept a top-level
  // array as well, so a harmless API envelope change is easier to diagnose.
  JsonArrayConst countries = doc["countries"].as<JsonArrayConst>();
  if (countries.isNull()) {
    countries = doc.as<JsonArrayConst>();
  }

  if (countries.isNull()) {
    Serial.println("[OnlineRadios] Invalid countries response.");
    return false;
  }


  for (JsonObjectConst item : countries) {
    OnlineRadioCountry country;

    country.name = getStringField(item, "name");
    country.countryCode = getStringField(item, "code", "country");
    country.stationCount = item["stations"] | 0;

    country.name.trim();
    country.countryCode.trim();
    country.countryCode.toUpperCase();

    if (country.name.length() == 0 || country.countryCode.length() != 2) {
      continue;
    }

    result.push_back(country);
  }

  Serial.printf("[OnlineRadios] Countries retrieved: %u\n",
                (unsigned int)result.size());
  return true;
}

bool OnlineRadios::getStations(const String& countryCode,
                               const String& filter,
                               int offset,
                               int pageSize,
                               std::vector<Station>& result,
                               bool& hasNextPage) {
  result.clear();
  hasNextPage = false;

  if (offset < 0 || pageSize <= 0 || pageSize > 100) {
    Serial.println("[OnlineRadios] Invalid pagination parameters.");
    return false;
  }

  String code = countryCode;
  code.trim();
  code.toLowerCase();

  if (code.length() != 2) {
    Serial.println("[OnlineRadios] Invalid country code.");
    return false;
  }

  String path = "/stations?country=" + code;
  path += "&hls=false";
  path += "&limit=" + String(pageSize);
  path += "&offset=" + String(offset);

  String query = filter;
  query.trim();
  if (query.length() > 0) {
    if (query.length() < 2 || query.length() > 80) {
      Serial.println("[OnlineRadios] Search text must contain 2-80 characters.");
      return false;
    }
    path += "&q=" + urlEncode(query);
  }

  JsonDocument doc;
  if (!getApiData(path, doc)) {
    return false;
  }

  JsonArrayConst stations = doc["stations"].as<JsonArrayConst>();
  if (stations.isNull()) {
    Serial.println("[OnlineRadios] Invalid station response: missing stations array.");
    return false;
  }

  for (JsonObjectConst item : stations) {
    //kk
    /*
    Serial.printf(
      "[OnlineRadios] %s | API country: %s | Tags: %s\n",
      item["name"] | "",
      item["country"] | "",
      item["tags"].as<String>().c_str());
*/
    //kk

    Station current;

    // Prefix provider ID so IDs from different directories cannot collide.
    String id;
    if (!item["id"].isNull()) {
      id = item["id"].as<String>();
    }
    if (id.length() == 0) {
      continue;
    }

    current.stationUUID = "onlineradios:" + id;
    current.name = getStringField(item, "name");
    current.streamURL = getStringField(item, "stream_url");
    current.favicon = getStringField(item, "logo_url");

    String contentType = getStringField(item, "content_type");
    contentType.toLowerCase();

    if (contentType.indexOf("mpeg") >= 0 || contentType.indexOf("mp3") >= 0) {
      current.codec = "MP3";
    } else if (contentType.indexOf("aac") >= 0) {
      current.codec = "AAC";
    } else if (contentType.indexOf("ogg") >= 0 || contentType.indexOf("opus") >= 0) {
      current.codec = "OGG";
    } else if (contentType.indexOf("flac") >= 0) {
      current.codec = "FLAC";
    } else {
      current.codec = contentType.length() > 0 ? contentType : "Unknown";
    }

    current.language = "";
    current.tags = "";

    JsonArrayConst tags = item["tags"].as<JsonArrayConst>();
    for (JsonVariantConst tag : tags) {
      String value = tag.as<String>();
      if (value.length() == 0) continue;
      if (current.tags.length() > 0) current.tags += ", ";
      current.tags += value;
    }

    // These values are not supplied as station health/bitrate fields
    // by the documented OnlineRadios station object.
    current.bitrate = 0;
    current.online = false;

    if (current.name.length() == 0 || current.streamURL.length() == 0) {
      continue;
    }

    result.push_back(current);
  }

  // next_offset is null on the last page.
  hasNextPage = !doc["next_offset"].isNull();

  Serial.printf("[OnlineRadios] Stations retrieved: %u\n",
                (unsigned int)result.size());
  Serial.printf("[OnlineRadios] Next page: %s\n",
                hasNextPage ? "yes" : "no");

  return true;
}
