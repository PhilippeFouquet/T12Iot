#pragma once
#include <M5Unified.h>
#include "T12Config.h"
#include "T12M5UI.h"
#include "T12Net.h"
#include "T12OTA.h"
#include "T12Storage.h"

#ifndef T12IOT_VERSION
#define T12IOT_VERSION "0.0.0"
#endif

class T12App
{
public:
    T12Storage storage;
    T12Config config;
    T12Net net;
    T12M5UI ui;

    void begin(const String &appName, const String &firmwareVersion)
    {
        _appName = appName;
        _version = firmwareVersion;

        if (_version.startsWith("v") || _version.startsWith("V"))
        {
            _version.remove(0, 1);
        }

        auto cfg = M5.config();
        M5.begin(cfg);
        Serial.begin(115200);

        delay(200);

        Serial.printf("\n=== %s v%s Booting ===\n", _appName.c_str(), _version.c_str());

        bool sdOk = storage.begin();
        Serial.printf("[SD] Mounted: %s\n", sdOk ? "YES" : "NO");

        bool cfgOk = config.begin("/admin/config.json");
        Serial.printf("[CFG] Loaded: %s\n", cfgOk ? "YES" : "NO (using defaults)");
        config.dumpToSerial();

        String ssid = config.network().getString("ssid");
        String pass = config.network().getString("password");
        String tz = config.network().getString("timezone", "AEST-10AEDT,M10.1.0,M4.1.0/3");

        if (ssid.isEmpty())
        {
            Serial.println("[NET] Wi-Fi skipped: network.ssid is empty in /admin/config.json");
        }
        else
        {
            M5.Display.fillScreen(TFT_BLACK);
            M5.Display.setTextColor(TFT_CYAN, TFT_BLACK);
            M5.Display.setTextSize(2);
            M5.Display.setCursor(16, 90);
            M5.Display.println("Connecting Wi-Fi...");
            M5.Display.setTextSize(1);
            M5.Display.setCursor(16, 120);
            M5.Display.println(ssid);

            Serial.printf("[NET] Connecting to '%s'...\n", ssid.c_str());
            if (net.begin(ssid, pass, tz))
            {
                Serial.printf("[NET] Connected! IP: %s | Time: %s\n",
                              net.ipString().c_str(), net.nowString().c_str());
                storage.log("INFO", "Booted " + _appName + " v" + _version + " | IP: " + net.ipString(), net.nowString());
            }
            else
            {
                Serial.println("[NET] Wi-Fi connection timed out!");
                storage.log("WARN", "Booted " + _appName + " v" + _version + " (Offline)", net.nowString());
            }
        }
    }

    T12ReleaseInfo checkForUpdate()
    {
        String owner = config.ota().getString("owner");
        String repo = config.ota().getString("repo");
        String asset = config.ota().getString("asset", "firmware.bin");
        return T12OTA::checkUpdate(owner, repo, _version, asset);
    }

    void update()
    {
        M5.update();
        net.update();
        ui.update(*this);
    }

    const String &appName() const { return _appName; }
    const String &version() const { return _version; }

    String libVersion() const { return String(T12IOT_VERSION); }

private:
    String _appName;
    String _version;
};
