#ifndef RADIO_BROWSER_H
#define RADIO_BROWSER_H

#include <Arduino.h>
#include <vector>
#include <ArduinoJson.h>
#include "Station.h"

// Country information returned by the Radio Browser directory.
struct RadioCountry {
  String name;
  String countryCode;
  int stationCount;
};

class RadioBrowser {
public:
  // Retrieve the available countries (up to MAX_COUNTRIES).
  bool getCountries(std::vector<RadioCountry>& result);

  // Retrieve one page of stations for a country.
  // filter is searched independently against station name, tags and language,
  // then the results are combined and deduplicated by station UUID.
  bool getStations(const String& countryCode,
                   const String& filter,
                   int offset,
                   int pageSize,
                   std::vector<Station>& result,
                   bool& hasNextPage);

  // Return continent number: Asia=1, Europe=2, Africa=3,
  // North America=4, South America=5, Oceania=6, unknown=0.
  int getCountryContinent(const String& countryCode) const;

private:
  static const int MAX_COUNTRIES = 250;

  bool getApiData(const String& path, JsonDocument& doc);
  String urlEncode(const String& input) const;
};

#endif
