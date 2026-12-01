#include "T12Net.h"
#include <M5Unified.h>
#include <WiFi.h>
#include <time.h>

bool T12Net::begin(const String &ssid, const String &password, const String &tz, uint32_t timeoutMs)
{
    _ssid = ssid;
    _password = password;
    _tz = tz;

    setenv("TZ", _tz.c_str(), 1);
    tzset();

    if (_ssid.isEmpty())
        return false;

    WiFi.mode(WIFI_STA);
    WiFi.begin(_ssid.c_str(), _password.c_str());

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - start) < timeoutMs)
    {
        delay(200);
    }

    if (WiFi.status() == WL_CONNECTED)
    {
        syncNtpAndRtc(_tz);
        return true;
    }
    return false;
}

void T12Net::update()
{
    if (_ssid.isEmpty())
        return;
    if (WiFi.status() != WL_CONNECTED && (millis() - _lastReconnectAttempt) > 15000)
    {
        _lastReconnectAttempt = millis();
        WiFi.disconnect();
        WiFi.begin(_ssid.c_str(), _password.c_str());
    }
}

bool T12Net::isConnected() const
{
    return WiFi.status() == WL_CONNECTED;
}

int T12Net::rssi() const
{
    return isConnected() ? WiFi.RSSI() : -100;
}

String T12Net::ipString() const
{
    return isConnected() ? WiFi.localIP().toString() : "Offline";
}

bool T12Net::syncNtpAndRtc(const String &tz)
{
    if (!isConnected())
        return false;

    configTzTime(tz.c_str(), "pool.ntp.org", "://google.com");

    struct tm timeinfo;
    if (!getLocalTime(&timeinfo, 5000))
    {
        return false;
    }

    if (M5.Rtc.isEnabled())
    {
        M5.Rtc.setDateTime(&timeinfo);
    }
    return true;
}

String T12Net::nowString() const
{
    struct tm timeinfo;
    if (getLocalTime(&timeinfo, 10))
    {
        std::array<char, 32> buf{};
        strftime(buf.data(), buf.size(), "%Y-%m-%d %H:%M:%S", &timeinfo);
        return String(buf.data());
    }
    if (M5.Rtc.isEnabled())
    {
        auto dt = M5.Rtc.getDateTime();
        std::array<char, 32> buf{};
        snprintf(buf.data(), buf.size(), "%04d-%02d-%02d %02d:%02d:%02d",
                 dt.date.year, dt.date.month, dt.date.date,
                 dt.time.hours, dt.time.minutes, dt.time.seconds);
        return String(buf.data());
    }
    return "0000-00-00 00:00:00";
}

String T12Net::shortTimeString() const
{
    String full = nowString();
    return (full.length() >= 16) ? full.substring(11, 16) : "--:--";
}
