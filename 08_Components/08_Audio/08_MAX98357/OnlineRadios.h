#ifndef ONLINE_RADIOS_H
#define ONLINE_RADIOS_H

#include <Arduino.h>
#include <vector>
#include <ArduinoJson.h>
#include "Station.h"

// Country information returned by OnlineRadios.app.
struct OnlineRadioCountry {
  String name;
  String countryCode;
  int stationCount;
};

class OnlineRadios {
public:
  // Retrieve countries available in the OnlineRadios directory.
  bool getCountries(std::vector<OnlineRadioCountry>& result);

  // Retrieve one page of stations.
  // filter is passed as the API's q parameter (station name/tags).
  // The API returns next_offset; hasNextPage reflects whether it is non-null.
  bool getStations(const String& countryCode,
                   const String& filter,
                   int offset,
                   int pageSize,
                   std::vector<Station>& result,
                   bool& hasNextPage);

  int getCountryContinent(const String& countryCode) const;

private:
  bool getApiData(const String& path, JsonDocument& doc);
  String urlEncode(const String& input) const;
  String getStringField(JsonObjectConst item,
                        const char* first,
                        const char* second = nullptr) const;
};

#endif
