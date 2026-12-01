#pragma once
#include <Arduino.h>
#include <M5Unified.h>
#include <functional>
#include <vector>
#include "T12OTA.h"

class T12App; // Forward declaration

// Base class for all M5 screens in T12Iot
class T12Screen
{
public:
    virtual ~T12Screen() = default;
    virtual const char *title() const = 0;
    virtual void onEnter(T12App &app) {}
    virtual void onDraw(T12App &app, M5GFX &lcd) = 0;
    virtual void onUpdate(T12App &app) {}
    virtual void onTouch(T12App &app, int x, int y) {}

    void requestRedraw() { _dirty = true; }
    bool isDirty() const { return _dirty; }
    void clearDirty() { _dirty = false; }

protected:
    // Usable content area below the 24px top status bar
    static constexpr int CONTENT_Y = 26;
    static constexpr int CONTENT_H = 214;

private:
    bool _dirty = true;
};

// 0. Dedicated OTA View (consumes T12ReleaseInfo and drives T12OTA::installUpdate)
class T12OtaScreen : public T12Screen
{
public:
    explicit T12OtaScreen(const String &nextScreenId = "title") : _nextScreenId(nextScreenId) {}
    const char *title() const override { return "Firmware Update"; }

    void setReleaseInfo(const T12ReleaseInfo &info)
    {
        _info = info;
        _installing = false;
        _progress = -1;
        _statusText = "";
        requestRedraw();
    }

    void setNextScreen(const String &nextScreenId) { _nextScreenId = nextScreenId; }

    void onDraw(T12App &app, M5GFX &lcd) override;
    void onTouch(T12App &app, int x, int y) override;

private:
    void drawProgress(M5GFX &lcd, const String &status, int pct);

    String _nextScreenId;
    T12ReleaseInfo _info;
    bool _installing = false;
    int _progress = -1;
    String _statusText;
};

// 1. Title Screen Template (Splash + Start / Setup buttons)
class T12TitleScreen : public T12Screen
{
public:
    T12TitleScreen(const String &appName, const String &version, const String &subtitle = "");
    const char *title() const override { return _appName.c_str(); }
    void onDraw(T12App &app, M5GFX &lcd) override;
    void onTouch(T12App &app, int x, int y) override;

    void setTargets(const String &startScreenId, const String &setupScreenId)
    {
        _startId = startScreenId;
        _setupId = setupScreenId;
    }

private:
    String _appName;
    String _version;
    String _subtitle;
    String _startId = "app";
    String _setupId = "setup";
};

// 2. Setup Screen Template (Interactive Toggle, Numeric Stepper & Action items)
struct T12SetupItem
{
    enum Type
    {
        Toggle,
        IntStepper,
        Action
    };
    Type type;
    String label;
    String section;
    String key;
    int step = 1;
    int minVal = 1;
    int maxVal = 3600;
    std::function<void(T12App &)> onAction;
};

class T12SetupScreen : public T12Screen
{
public:
    explicit T12SetupScreen(const String &backScreenId = "app") : _backId(backScreenId) {}
    const char *title() const override { return "Setup"; }

    void addToggle(const String &label, const String &section, const String &key);
    void addStepper(const String &label, const String &section, const String &key,
                    int step = 1, int minVal = 1, int maxVal = 3600);
    void addAction(const String &label, std::function<void(T12App &)> callback);

    void onDraw(T12App &app, M5GFX &lcd) override;
    void onTouch(T12App &app, int x, int y) override;

private:
    String _backId;
    std::vector<T12SetupItem> _items;
};

// 3. Main Application Screen Template (Content area + Bottom Nav Bar)
class T12AppScreen : public T12Screen
{
public:
    explicit T12AppScreen(const String &screenTitle = "Monitor") : _title(screenTitle) {}
    const char *title() const override { return _title.c_str(); }

    void setNavTargets(const String &leftId, const String &leftLabel,
                       const String &rightId, const String &rightLabel)
    {
        _leftId = leftId;
        _leftLabel = leftLabel;
        _rightId = rightId;
        _rightLabel = rightLabel;
    }

    void onDraw(T12App &app, M5GFX &lcd) override;
    void onTouch(T12App &app, int x, int y) override;

protected:
    virtual void drawBody(T12App &app, M5GFX &lcd) {}

private:
    String _title;
    String _leftId = "setup";
    String _leftLabel = "Setup";
    String _rightId = "custom";
    String _rightLabel = "Sensors";
};

// 4. Custom Screen Template (Freeform canvas below status bar + Back button)
class T12CustomScreen : public T12Screen
{
public:
    T12CustomScreen(const String &screenTitle, const String &backScreenId = "app")
        : _title(screenTitle), _backId(backScreenId) {}
    const char *title() const override { return _title.c_str(); }

    void onDraw(T12App &app, M5GFX &lcd) override;
    void onTouch(T12App &app, int x, int y) override;

protected:
    virtual void drawCustom(T12App &app, M5GFX &lcd) {}

private:
    String _title;
    String _backId;
};

// M5Unified Screen Manager
class T12M5UI
{
public:
    void registerScreen(const String &id, T12Screen *screen);
    bool setScreen(const String &id, T12App &app);
    void update(T12App &app);
    void drawStatusBar(T12App &app);

private:
    struct Entry
    {
        String id;
        T12Screen *screen;
    };
    std::vector<Entry> _screens;
    T12Screen *_current = nullptr;
    unsigned long _lastBarDraw = 0;
};
