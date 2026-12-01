#include "T12Storage.h"
#include <SD.h>
#include <SPI.h>

bool T12Storage::begin(uint8_t csPin)
{
    _mounted = SD.begin(csPin, SPI, 25000000);
    if (_mounted)
    {
        if (!SD.exists("/logs"))
            SD.mkdir("/logs");
        if (!SD.exists("/data"))
            SD.mkdir("/data");
        if (!SD.exists("/admin"))
            SD.mkdir("/admin");
    }
    return _mounted;
}

bool T12Storage::appendCsv(const char *path, const char *header, const String &row)
{
    if (!_mounted)
        return false;

    bool isNew = !SD.exists(path);
    File f = SD.open(path, FILE_APPEND);
    if (!f)
        return false;

    if (isNew && header && strlen(header) > 0)
    {
        f.println(header);
    }
    f.println(row);
    f.close();
    return true;
}

bool T12Storage::log(const char *level, const String &message, const String &timestamp)
{
    if (!_mounted)
        return false;

    File f = SD.open("/logs/system.log", FILE_APPEND);
    if (!f)
        return false;

    if (!timestamp.isEmpty())
    {
        f.printf("[%s] [%s] %s\n", timestamp.c_str(), level, message.c_str());
    }
    else
    {
        f.printf("[%lu ms] [%s] %s\n", millis(), level, message.c_str());
    }
    f.close();
    return true;
}

uint64_t T12Storage::freeMB() const
{
    if (!_mounted)
        return 0;
    uint64_t total = SD.totalBytes();
    uint64_t used = SD.usedBytes();
    return (total > used) ? ((total - used) / (1024ULL * 1024ULL)) : 0;
}

bool T12Storage::deleteRecursive(fs::FS &fs, const char *path)
{
    File dir = fs.open(path);
    if (!dir || !dir.isDirectory())
    {
        if (dir)
            dir.close();
        return false;
    }

    File entry = dir.openNextFile();
    while (entry)
    {
        String entryPath = String(path);
        if (!entryPath.endsWith("/"))
            entryPath += "/";
        entryPath += entry.name();

        bool isDir = entry.isDirectory();
        entry.close();

        if (isDir)
        {
            if (!deleteRecursive(fs, entryPath.c_str()))
            {
                dir.close();
                return false;
            }
            if (!fs.rmdir(entryPath.c_str()))
            {
                dir.close();
                return false;
            }
        }
        else
        {
            if (!fs.remove(entryPath.c_str()))
            {
                dir.close();
                return false;
            }
        }
        entry = dir.openNextFile();
    }

    dir.close();
    return true;
}

bool T12Storage::wipeAll()
{
    if (!_mounted)
        return false;

    bool ok = deleteRecursive(SD, "/");
    if (ok)
    {
        SD.mkdir("/logs");
        SD.mkdir("/data");
        SD.mkdir("/admin");
    }
    return ok;
}

bool T12Storage::wipeUserData()
{
    if (!_mounted)
        return false;

    deleteRecursive(SD, "/data");
    deleteRecursive(SD, "/logs");
    SD.mkdir("/data");
    SD.mkdir("/logs");
    return true;
}
