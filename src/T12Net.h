#pragma once
#include <Arduino.h>

class T12Net
{
public:
    bool begin(const String &ssid, const String &password, const String &tz, uint32_t timeoutMs = 15000);
    void update();

    bool isConnected() const;
    int rssi() const;
    String ipString() const;

    bool syncNtpAndRtc(const String &tz);
    String nowString() const;
    String shortTimeString() const;

private:
    String _ssid;
    String _password;
    String _tz;
    unsigned long _lastReconnectAttempt = 0;
};
