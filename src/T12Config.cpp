#include <Preferences.h>
#include <SD.h>

#include "T12Config.h"

// --- T12ConfigSection ---

T12ConfigSection::T12ConfigSection(JsonDocument &root, const char *sectionName)
    : _root(root), _sectionName(sectionName) {}

JsonObject T12ConfigSection::ensureObject()
{
    if (_root[_sectionName].is<JsonObject>())
    {
        return _root[_sectionName].as<JsonObject>();
    }
    return _root[_sectionName].to<JsonObject>();
}

JsonObjectConst T12ConfigSection::getObjectConst() const
{
    return _root[_sectionName].as<JsonObjectConst>();
}

bool T12ConfigSection::hasKey(const char *key) const
{
    JsonObjectConst obj = getObjectConst();
    return !obj.isNull() && !obj[key].isNull();
}

String T12ConfigSection::getString(const char *key, const char *defaultVal)
{
    JsonObject obj = ensureObject();
    if (obj[key].isNull())
        obj[key] = defaultVal;
    return obj[key].as<String>();
}

int32_t T12ConfigSection::getInt(const char *key, int32_t defaultVal)
{
    JsonObject obj = ensureObject();
    if (obj[key].isNull())
        obj[key] = defaultVal;
    return obj[key].as<int32_t>();
}

uint32_t T12ConfigSection::getUInt(const char *key, uint32_t defaultVal)
{
    JsonObject obj = ensureObject();
    if (obj[key].isNull())
        obj[key] = defaultVal;
    return obj[key].as<uint32_t>();
}

float T12ConfigSection::getFloat(const char *key, float defaultVal)
{
    JsonObject obj = ensureObject();
    if (obj[key].isNull())
        obj[key] = defaultVal;
    return obj[key].as<float>();
}

bool T12ConfigSection::getBool(const char *key, bool defaultVal)
{
    JsonObject obj = ensureObject();
    if (obj[key].isNull())
        obj[key] = defaultVal;
    return obj[key].as<bool>();
}

void T12ConfigSection::setString(const char *key, const String &val)
{
    ensureObject()[key] = val;
}

void T12ConfigSection::setInt(const char *key, int32_t val)
{
    ensureObject()[key] = val;
}

void T12ConfigSection::setUInt(const char *key, uint32_t val)
{
    ensureObject()[key] = val;
}

void T12ConfigSection::setFloat(const char *key, float val)
{
    ensureObject()[key] = val;
}

void T12ConfigSection::setBool(const char *key, bool val)
{
    ensureObject()[key] = val;
}

// --- T12Config ---

bool T12Config::begin(const char *sdPath)
{
    _doc.clear();
    bool loaded = loadFromNVS();

    if (SD.exists(sdPath))
    {
        File f = SD.open(sdPath, FILE_READ);
        if (f)
        {
            JsonDocument sdDoc;
            DeserializationError err = deserializeJson(sdDoc, f);
            f.close();

            if (!err && sdDoc.is<JsonObject>())
            {
                // Merge SD card sections over NVS so SD card acts as easy user override
                for (JsonPair sec : sdDoc.as<JsonObject>())
                {
                    if (sec.value().is<JsonObject>())
                    {
                        JsonObject dst = _doc[sec.key()].is<JsonObject>()
                                             ? _doc[sec.key()].as<JsonObject>()
                                             : _doc[sec.key()].to<JsonObject>();
                        for (JsonPair kv : sec.value().as<JsonObject>())
                        {
                            dst[kv.key()] = kv.value();
                        }
                    }
                }
                loaded = true;
            }
        }
    }

    seedDefaults();
    saveToNVS();

    // Auto-generate a template /config.json on SD card if none exists yet
    if (!SD.exists(sdPath))
    {
        save(sdPath);
    }

    return loaded && !network().getString("ssid").isEmpty();
}

void T12Config::seedDefaults()
{
    network().getString("ssid", "");
    network().getString("password", "");
    network().getString("timezone", "AEST-10AEDT,M10.1.0,M4.1.0/3");

    ota().getString("owner", "");
    ota().getString("repo", "");
    ota().getString("asset", "firmware.bin");
    ota().getBool("auto_check", true);

    system().getString("device_name", "M5Core2-Node");
    system().getBool("logging_enabled", true);
    system().getString("log_level", "INFO");
}

bool T12Config::save(const char *sdPath)
{
    saveToNVS();

    String pathStr(sdPath);
    int lastSlash = pathStr.lastIndexOf('/');
    if (lastSlash > 0)
    {
        String dir = pathStr.substring(0, lastSlash);
        if (!SD.exists(dir.c_str()))
        {
            SD.mkdir(dir.c_str());
        }
    }

    File f = SD.open(sdPath, FILE_WRITE);
    if (!f)
        return false;

    size_t written = serializeJsonPretty(_doc, f);
    f.close();
    return written > 0;
}

bool T12Config::loadFromNVS()
{
    Preferences prefs;
    if (!prefs.begin("t12iot_cfg", true))
        return false;

    String raw = prefs.getString("json", "");
    prefs.end();

    if (raw.isEmpty())
        return false;
    return deserializeJson(_doc, raw) == DeserializationError::Ok;
}

void T12Config::saveToNVS()
{
    Preferences prefs;
    if (!prefs.begin("t12iot_cfg", false))
        return;

    String raw;
    serializeJson(_doc, raw);
    prefs.putString("json", raw);
    prefs.end();
}

void T12Config::dumpToSerial() const
{
    serializeJsonPretty(_doc, Serial);
    Serial.println();
}
