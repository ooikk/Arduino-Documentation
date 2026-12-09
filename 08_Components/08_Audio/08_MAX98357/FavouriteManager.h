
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
