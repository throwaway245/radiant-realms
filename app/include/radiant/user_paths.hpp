#pragma once

#include <cstdlib>
#include <filesystem>
#include <string>

namespace radiant {

// Keep user data out of the installation/source tree so packaged Windows builds
// remain writable and saves survive upgrades.
inline std::filesystem::path saveFilePath() {
#ifdef _WIN32
  if (const char* appData = std::getenv("APPDATA")) {
    return std::filesystem::path(appData) / "RadiantRealms" / "save.dat";
  }
#else
  if (const char* dataHome = std::getenv("XDG_DATA_HOME")) {
    return std::filesystem::path(dataHome) / "radiant-realms" / "save.dat";
  }
  if (const char* home = std::getenv("HOME")) {
    return std::filesystem::path(home) / ".local" / "share" / "radiant-realms" / "save.dat";
  }
#endif
  return std::filesystem::current_path() / "radiant-realms.save";
}

// Authored levels from the level editor live next to the campaign save.
inline std::filesystem::path levelDirectory() {
#ifdef _WIN32
  if (const char* appData = std::getenv("APPDATA")) {
    return std::filesystem::path(appData) / "RadiantRealms" / "levels";
  }
#else
  if (const char* dataHome = std::getenv("XDG_DATA_HOME")) {
    return std::filesystem::path(dataHome) / "radiant-realms" / "levels";
  }
  if (const char* home = std::getenv("HOME")) {
    return std::filesystem::path(home) / ".local" / "share" / "radiant-realms" / "levels";
  }
#endif
  return std::filesystem::current_path() / "levels";
}

inline void ensureParentDirectory(const std::filesystem::path& filePath) {
  std::error_code error;
  std::filesystem::create_directories(filePath.parent_path(), error);
}

}  // namespace radiant
