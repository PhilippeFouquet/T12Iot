#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

// Lightweight proxy for reading/writing a named group of settings
class T12ConfigSection
{
public:
    T12ConfigSection(JsonDocument &root, const char *sectionName);

    // Typed getters with default fallback (also seeds default if missing)
    String getString(const char *key, const char *defaultVal = "");
    int32_t getInt(const char *key, int32_t defaultVal = 0);
    uint32_t getUInt(const char *key, uint32_t defaultVal = 0);
    float getFloat(const char *key, float defaultVal = 0.0f);
    bool getBool(const char *key, bool defaultVal = false);

    // Typed setters
    void setString(const char *key, const String &val);
    void setInt(const char *key, int32_t val);
    void setUInt(const char *key, uint32_t val);
    void setFloat(const char *key, float val);
    void setBool(const char *key, bool val);

    bool hasKey(const char *key) const;

private:
    JsonObject ensureObject();
    JsonObjectConst getObjectConst() const;

    JsonDocument &_root;
    const char *_sectionName;
};

class T12Config
{
public:
    bool begin(const char *sdPath = "/admin/config.json");
    bool save(const char *sdPath = "/admin/config.json");

    // Built-in library parameter groups
    T12ConfigSection network() { return T12ConfigSection(_doc, "network"); }
    T12ConfigSection ota() { return T12ConfigSection(_doc, "ota"); }
    T12ConfigSection system() { return T12ConfigSection(_doc, "system"); }

    // Custom application parameter groups (e.g. cfg.section("sensors"), cfg.section("mqtt"))
    T12ConfigSection section(const char *name) { return T12ConfigSection(_doc, name); }

    // Debug helper: prints formatted JSON to Serial
    void dumpToSerial() const;

private:
    void seedDefaults();
    bool loadFromNVS();
    void saveToNVS();

    JsonDocument _doc;
};
