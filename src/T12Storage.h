#pragma once
#include <Arduino.h>

#include <FS.h>

class T12Storage
{
public:
    bool begin(uint8_t csPin = 4);
    bool isMounted() const { return _mounted; }

    bool appendCsv(const char *path, const char *header, const String &row);
    bool log(const char *level, const String &message, const String &timestamp = "");
    uint64_t freeMB() const;

    // Recursively deletes all files and folders on the SD card
    bool wipeAll();
    bool wipeUserData();

private:
    bool deleteRecursive(fs::FS &fs, const char *path);

    bool _mounted = false;
};
