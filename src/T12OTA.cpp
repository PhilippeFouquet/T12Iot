#include "T12OTA.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <HTTPUpdate.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

bool T12OTA::isNewerVersion(String remoteTag, String currentVer)
{
    if (remoteTag.startsWith("v") || remoteTag.startsWith("V"))
        remoteTag.remove(0, 1);
    if (currentVer.startsWith("v") || currentVer.startsWith("V"))
        currentVer.remove(0, 1);

    int rMaj = 0, rMin = 0, rPat = 0;
    int cMaj = 0, cMin = 0, cPat = 0;
    sscanf(remoteTag.c_str(), "%d.%d.%d", &rMaj, &rMin, &rPat);
    sscanf(currentVer.c_str(), "%d.%d.%d", &cMaj, &cMin, &cPat);

    if (rMaj != cMaj)
        return rMaj > cMaj;
    if (rMin != cMin)
        return rMin > cMin;
    return rPat > cPat;
}

T12ReleaseInfo T12OTA::checkUpdate(const String &owner,
                                   const String &repo,
                                   const String &currentVersion,
                                   const String &assetName)
{
    T12ReleaseInfo info;
    info.currentVersion = currentVersion;

    if (WiFi.status() != WL_CONNECTED)
    {
        info.errorMessage = "Wi-Fi offline";
        return info;
    }
    if (owner.isEmpty() || repo.isEmpty())
    {
        info.errorMessage = "Missing GitHub owner/repo";
        return info;
    }

    WiFiClientSecure client;
    client.setInsecure();
    client.setHandshakeTimeout(15);

    HTTPClient http;
    http.setTimeout(15000);
    http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);

    String apiUrl = "https";
    apiUrl += "://";
    apiUrl += "api.";
    apiUrl += "github.com";
    apiUrl += "/repos/";
    apiUrl += owner;
    apiUrl += "/";
    apiUrl += repo;
    apiUrl += "/releases/latest";

    if (!http.begin(client, apiUrl))
    {
        info.errorMessage = "HTTP begin failed";
        return info;
    }

    http.addHeader("User-Agent", "T12Iot-Core2-OTA");
    http.addHeader("Accept", "application/vnd.github+json");

    int httpCode = http.GET();
    if (httpCode != HTTP_CODE_OK)
    {
        info.errorMessage = "GitHub API HTTP " + String(httpCode);
        http.end();
        return info;
    }

    String payload = http.getString();
    http.end();

    // ArduinoJson v7 array index [0] preserved for all asset fields
    JsonDocument filter;
    filter["tag_name"] = true;
    filter["assets"][0]["name"] = true;
    filter["assets"][0]["browser_download_url"] = true;
    filter["assets"][0]["download_count"] = true;

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, payload, DeserializationOption::Filter(filter));
    if (err)
    {
        info.errorMessage = String("JSON parse error: ") + err.c_str();
        return info;
    }

    info.latestTag = doc["tag_name"] | "";
    for (JsonObject asset : doc["assets"].as<JsonArray>())
    {
        const char *name = asset["name"] | "";
        if (String(name) == assetName)
        {
            info.downloadUrl = asset["browser_download_url"] | "";
            info.downloadCount = asset["download_count"] | 0;
            break;
        }
    }

    if (info.latestTag.isEmpty() || info.downloadUrl.isEmpty())
    {
        info.errorMessage = "Release asset not found: " + assetName;
        return info;
    }

    info.checkSucceeded = true;
    info.updateAvailable = isNewerVersion(info.latestTag, currentVersion);
    return info;
}

bool T12OTA::installUpdate(const String &downloadUrl,
                           ProgressCallback onProgress,
                           StatusCallback onStatus,
                           String *outError)
{
    if (WiFi.status() != WL_CONNECTED)
    {
        if (outError)
            *outError = "Wi-Fi offline";
        return false;
    }

    if (onStatus)
        onStatus("Connecting to GitHub CDN...");
    if (onProgress)
        onProgress(0);

    WiFiClientSecure client;
    client.setInsecure();

    httpUpdate.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
    httpUpdate.onProgress([&onProgress](int cur, int total)
                          {
    if (onProgress && total > 0) {
      onProgress((cur * 100) / total);
    } });

    if (onStatus)
        onStatus("Downloading & flashing firmware...");
    t_httpUpdate_return ret = httpUpdate.update(client, downloadUrl);

    if (ret == HTTP_UPDATE_FAILED)
    {
        if (outError)
            *outError = httpUpdate.getLastErrorString();
        return false;
    }

    if (onProgress)
        onProgress(100);
    if (onStatus)
        onStatus("Upgrade complete, rebooting...");
    return true;
}
