#ifndef STATION_H
#define STATION_H

#include <Arduino.h>

struct Station {
  String stationUUID;  // Unique station identifier; useful for favourites
  String name;         // Display name
  String streamURL;    // Actual audio streaming URL
  String favicon;      // Station logo/image URL from Radio Browser
  String codec;        // MP3, AAC, OGG, etc.
  String language;     // Station language
  String tags;         // Genre and other classifications

  int bitrate;  // Stream bitrate
  bool online;  // Last known station availability
};

#endif
