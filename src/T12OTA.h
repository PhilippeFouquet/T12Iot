#pragma once
#include <Arduino.h>
#include <functional>

struct T12ReleaseInfo
{
    bool checkSucceeded = false;
    bool updateAvailable = false;
    String currentVersion;
    String latestTag;
    String downloadUrl;
    int downloadCount = 0;
    String errorMessage;
};

class T12OTA
{
public:
    using ProgressCallback = std::function<void(int percent)>;
    using StatusCallback = std::function<void(const String &status)>;

    // Pure controller: checks GitHub Releases and returns release metadata without drawing
    static T12ReleaseInfo checkUpdate(const String &owner,
                                      const String &repo,
                                      const String &currentVersion,
                                      const String &assetName = "firmware.bin");

    // Pure controller: downloads & flashes firmware, reporting progress/status via callbacks
    static bool installUpdate(const String &downloadUrl,
                              ProgressCallback onProgress = nullptr,
                              StatusCallback onStatus = nullptr,
                              String *outError = nullptr);

    static bool isNewerVersion(String remoteTag, String currentVer);
};
