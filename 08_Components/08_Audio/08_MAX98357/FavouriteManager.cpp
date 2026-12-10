
#include "FavouriteManager.h"

// --------------------------------------------------
// Generate an NVS key for a favourite field.
//
// Examples:
//   uuid0, name0, url0, codec0
//   uuid1, name1, url1, codec1
// --------------------------------------------------
String FavouriteManager::makeKey(const char* prefix, int index) {
  return String(prefix) + String(index);
}


// --------------------------------------------------
// Save a String value into NVS.
// --------------------------------------------------
bool FavouriteManager::saveString(const char* key, const String& value) {
  preferences.putString(key, value);

  return preferences.isKey(key);
}


// --------------------------------------------------
// Initialise Favourite Manager and open NVS namespace.
// --------------------------------------------------
bool FavouriteManager::begin() {
  if (initialized) {
    return true;
  }

  if (!preferences.begin("favourites", false)) {
    Serial.println("[FAV] Failed to open NVS namespace.");
    return false;
  }

  // Create the count entry on first initialisation.
  if (!preferences.isKey("count")) {
    if (preferences.putUInt("count", 0) == 0) {
      Serial.println("[FAV] Failed to initialise count.");
      preferences.end();
      return false;
    }
  }

  // Check stored count.
  unsigned int storedCount = preferences.getUInt("count", 0);

  if (storedCount > MAX_FAVOURITES) {
    Serial.println("[FAV] Invalid favourite count in NVS.");
    preferences.end();
    return false;
  }

  initialized = true;

  Serial.printf("[FAV] Initialised. %u favourite(s) stored.\n",
                storedCount);

  return true;
}


// --------------------------------------------------
// Return the number of saved favourites.
// --------------------------------------------------
int FavouriteManager::count() {
  if (!initialized) {
    return 0;
  }

  return preferences.getUInt("count", 0);
}


// --------------------------------------------------
// Add a station to favourites.
//
// Returns:
//   true  - successfully added
//   false - failed, duplicate, or full
// --------------------------------------------------
bool FavouriteManager::add(const Station& station) {
  if (!initialized) {
    Serial.println("[FAV] Manager not initialised.");
    return false;
  }

  if (station.stationUUID.length() == 0) {
    Serial.println("[FAV] Invalid station UUID.");
    return false;
  }

  int currentCount = count();

  if (currentCount >= MAX_FAVOURITES) {
    Serial.println("[FAV] Favourite list is full.");
    return false;
  }

  // Check for duplicate station UUID.
  Station existing;

  for (int i = 0; i < currentCount; i++) {
    if (get(i, existing)) {
      if (existing.stationUUID == station.stationUUID) {
        Serial.println("[FAV] Station already exists.");
        return false;
      }
    }
  }

  // Save the station fields using the next available index.
  String uuidKey = makeKey("uuid", currentCount);
  String nameKey = makeKey("name", currentCount);
  String urlKey = makeKey("url", currentCount);
  String faviconKey = makeKey("favicon", currentCount);
  String codecKey = makeKey("codec", currentCount);
  String langKey = makeKey("lang", currentCount);
  String tagsKey = makeKey("tags", currentCount);
  String rateKey = makeKey("rate", currentCount);

  bool success = true;

  success &= saveString(uuidKey.c_str(), station.stationUUID);
  success &= saveString(nameKey.c_str(), station.name);
  success &= saveString(urlKey.c_str(), station.streamURL);
  success &= saveString(faviconKey.c_str(), station.favicon);
  success &= saveString(codecKey.c_str(), station.codec);
  success &= saveString(langKey.c_str(), station.language);
  success &= saveString(tagsKey.c_str(), station.tags);

  preferences.putInt(rateKey.c_str(), station.bitrate);

  if (!preferences.isKey(rateKey.c_str())) {
    success = false;
  }

  if (!success) {
    Serial.println("[FAV] Failed to save station.");
    return false;
  }

  // Update the count only after the station fields are saved.
  if (preferences.putUInt("count", currentCount + 1) == 0) {
    Serial.println("[FAV] Failed to update favourite count.");
    return false;
  }
  // Comment off as same message will be printed by processCommand()
  // Serial.printf("[FAV] Added: %s\n", station.name.c_str());

  return true;
}


// --------------------------------------------------
// Retrieve a favourite by its zero-based index.
//
// Example:
//   get(0, station) retrieves the first favourite.
//
// Returns:
//   true  - station retrieved
//   false - invalid index or missing record
// --------------------------------------------------
bool FavouriteManager::get(int index, Station& station) {
  if (!initialized) {
    return false;
  }

  int currentCount = count();

  if (index < 0 || index >= currentCount) {
    return false;
  }

  String uuidKey = makeKey("uuid", index);
  String nameKey = makeKey("name", index);
  String urlKey = makeKey("url", index);
  String faviconKey = makeKey("favicon", index);
  String codecKey = makeKey("codec", index);
  String langKey = makeKey("lang", index);
  String tagsKey = makeKey("tags", index);
  String rateKey = makeKey("rate", index);

  // UUID is required to identify a valid saved record.
  if (!preferences.isKey(uuidKey.c_str())) {
    return false;
  }

  station.stationUUID = preferences.getString(uuidKey.c_str(), "");
  station.name = preferences.getString(nameKey.c_str(), "");
  station.streamURL = preferences.getString(urlKey.c_str(), "");
  station.favicon = preferences.getString(faviconKey.c_str(), "");
  station.codec = preferences.getString(codecKey.c_str(), "");
  station.language = preferences.getString(langKey.c_str(), "");
  station.tags = preferences.getString(tagsKey.c_str(), "");
  station.bitrate = preferences.getInt(rateKey.c_str(), 0);

  // Online status is not persisted; it must be refreshed.
  station.online = false;

  return true;
}

bool FavouriteManager::remove(int index) {
  if (!initialized) {
    return false;
  }

  int total = count();

  if (index < 0 || index >= total) {
    return false;
  }

  // Shift all subsequent favourites one position forward.
  for (int i = index; i < total - 1; i++) {
    Station nextStation;

    if (!get(i + 1, nextStation)) {
      return false;
    }

    String suffix = String(i);

    preferences.putString(("uuid" + suffix).c_str(), nextStation.stationUUID);
    preferences.putString(("name" + suffix).c_str(), nextStation.name);
    preferences.putString(("url" + suffix).c_str(), nextStation.streamURL);
    preferences.putString(("favicon" + suffix).c_str(), nextStation.favicon);
    preferences.putString(("codec" + suffix).c_str(), nextStation.codec);
    preferences.putString(("lang" + suffix).c_str(), nextStation.language);
    preferences.putString(("tags" + suffix).c_str(), nextStation.tags);
    preferences.putInt(("rate" + suffix).c_str(), nextStation.bitrate);
  }

  // Remove the old last entry.
  String suffix = String(total - 1);

  preferences.remove(("uuid" + suffix).c_str());
  preferences.remove(("name" + suffix).c_str());
  preferences.remove(("url" + suffix).c_str());
  preferences.remove(("favicon" + suffix).c_str());
  preferences.remove(("codec" + suffix).c_str());
  preferences.remove(("lang" + suffix).c_str());
  preferences.remove(("tags" + suffix).c_str());
  preferences.remove(("rate" + suffix).c_str());

  // Update the number of saved favourites.
  return preferences.putUInt("count", total - 1) > 0;
}
