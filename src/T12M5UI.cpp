#include "T12M5UI.h"
#include "T12Iot.h"

/* === T12OtaScreen === */

void T12OtaScreen::drawProgress(M5GFX &lcd, const String &status, int pct)
{
    lcd.fillRect(0, CONTENT_Y, lcd.width(), CONTENT_H, TFT_BLACK);

    lcd.setTextColor(TFT_CYAN, TFT_BLACK);
    lcd.setTextSize(2);
    lcd.setCursor(12, 42);
    lcd.printf("Upgrading to %s", _info.latestTag.c_str());

    lcd.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
    lcd.setTextSize(1);
    lcd.setCursor(12, 74);
    lcd.println(status);

    if (pct >= 0)
    {
        int barX = 12, barY = 105, barW = lcd.width() - 24, barH = 26;
        lcd.drawRect(barX, barY, barW, barH, TFT_WHITE);
        int fillW = ((barW - 4) * pct) / 100;
        lcd.fillRect(barX + 2, barY + 2, fillW, barH - 4, TFT_GREEN);

        lcd.setTextSize(2);
        lcd.setTextColor(TFT_WHITE, TFT_BLACK);
        lcd.setCursor(12, 145);
        lcd.printf("Progress: %d%%", pct);
    }
}

void T12OtaScreen::onDraw(T12App &app, M5GFX &lcd)
{
    if (_installing)
    {
        drawProgress(lcd, _statusText, _progress);
        return;
    }

    lcd.fillRect(0, CONTENT_Y, lcd.width(), CONTENT_H, TFT_BLACK);

    lcd.setTextColor(TFT_CYAN, TFT_BLACK);
    lcd.setTextSize(2);
    lcd.setCursor(12, 40);
    lcd.println(_info.updateAvailable ? "New Firmware Ready!" : "Firmware Status");

    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    lcd.setTextSize(1);
    lcd.setCursor(12, 74);
    lcd.printf("Current Version: v%s", _info.currentVersion.c_str());

    lcd.setCursor(12, 94);
    if (_info.checkSucceeded)
    {
        lcd.printf("Latest Release:  %s (%d downloads)", _info.latestTag.c_str(), _info.downloadCount);
    }
    else
    {
        lcd.setTextColor(TFT_ORANGE, TFT_BLACK);
        lcd.printf("Check Status:    %s", _info.errorMessage.c_str());
    }

    if (_info.updateAvailable)
    {
        lcd.fillRoundRect(15, 168, 135, 50, 8, TFT_DARKGREEN);
        lcd.drawRoundRect(15, 168, 135, 50, 8, TFT_WHITE);
        lcd.setTextDatum(MC_DATUM);
        lcd.setTextSize(2);
        lcd.setTextColor(TFT_WHITE, TFT_DARKGREEN);
        lcd.drawString("Upgrade", 82, 193);

        lcd.fillRoundRect(170, 168, 135, 50, 8, TFT_DARKGREY);
        lcd.drawRoundRect(170, 168, 135, 50, 8, TFT_WHITE);
        lcd.setTextColor(TFT_WHITE, TFT_DARKGREY);
        lcd.drawString("Skip", 237, 193);
        lcd.setTextDatum(TL_DATUM);
    }
    else
    {
        lcd.fillRoundRect(85, 168, 150, 50, 8, TFT_NAVY);
        lcd.drawRoundRect(85, 168, 150, 50, 8, TFT_WHITE);
        lcd.setTextDatum(MC_DATUM);
        lcd.setTextSize(2);
        lcd.setTextColor(TFT_WHITE, TFT_NAVY);
        lcd.drawString("Continue", 160, 193);
        lcd.setTextDatum(TL_DATUM);
    }
}

void T12OtaScreen::onTouch(T12App &app, int x, int y)
{
    if (_installing || y < 168 || y > 218)
        return;

    if (_info.updateAvailable)
    {
        if (x >= 15 && x <= 150)
        {
            _installing = true;
            M5.Power.setVibration(128);
            delay(80);
            M5.Power.setVibration(0);

            app.storage.log("INFO", "Starting OTA upgrade to " + _info.latestTag, app.net.nowString());

            String err;
            bool ok = T12OTA::installUpdate(
                _info.downloadUrl,
                [this](int pct)
                {
                    _progress = pct;
                    drawProgress(M5.Display, _statusText, pct);
                },
                [this](const String &status)
                {
                    _statusText = status;
                    drawProgress(M5.Display, _statusText, _progress);
                },
                &err);

            if (!ok)
            {
                _installing = false;
                _info.updateAvailable = false;
                _info.checkSucceeded = false;
                _info.errorMessage = "Upgrade failed: " + err;
                app.storage.log("ERROR", _info.errorMessage, app.net.nowString());
                requestRedraw();
            }
        }
        else if (x >= 170 && x <= 305)
        {
            app.ui.setScreen(_nextScreenId, app);
        }
    }
    else if (x >= 85 && x <= 235)
    {
        app.ui.setScreen(_nextScreenId, app);
    }
}

/* === T12TitleScreen === */

T12TitleScreen::T12TitleScreen(const String &appName, const String &version, const String &subtitle)
    : _appName(appName), _version(version), _subtitle(subtitle) {}

void T12TitleScreen::onDraw(T12App &app, M5GFX &lcd)
{
    if (_version.startsWith("v") || _version.startsWith("V"))
    {
        _version.remove(0, 1);
    }
    lcd.fillRect(0, CONTENT_Y, lcd.width(), CONTENT_H, TFT_BLACK);

    lcd.setTextDatum(MC_DATUM);
    lcd.setTextColor(TFT_CYAN, TFT_BLACK);
    lcd.setTextSize(3);
    lcd.drawString(_appName, 160, 75);

    lcd.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
    lcd.setTextSize(2);
    lcd.drawString("v" + _version, 160, 110);

    if (!_subtitle.isEmpty())
    {
        lcd.setTextSize(1);
        lcd.drawString(_subtitle, 160, 138);
    }

    lcd.fillRoundRect(20, 172, 130, 48, 8, TFT_DARKGREEN);
    lcd.drawRoundRect(20, 172, 130, 48, 8, TFT_WHITE);
    lcd.setTextColor(TFT_WHITE, TFT_DARKGREEN);
    lcd.setTextSize(2);
    lcd.drawString("Start", 85, 196);

    lcd.fillRoundRect(170, 172, 130, 48, 8, TFT_NAVY);
    lcd.drawRoundRect(170, 172, 130, 48, 8, TFT_WHITE);
    lcd.setTextColor(TFT_WHITE, TFT_NAVY);
    lcd.drawString("Setup", 235, 196);
    lcd.setTextDatum(TL_DATUM);
}

void T12TitleScreen::onTouch(T12App &app, int x, int y)
{
    if (y >= 172 && y <= 220)
    {
        if (x >= 20 && x <= 150)
        {
            app.ui.setScreen(_startId, app);
        }
        else if (x >= 170 && x <= 300)
        {
            app.ui.setScreen(_setupId, app);
        }
    }
}

/* === T12SetupScreen === */

void T12SetupScreen::addToggle(const String &label, const String &section, const String &key)
{
    T12SetupItem item;
    item.type = T12SetupItem::Toggle;
    item.label = label;
    item.section = section;
    item.key = key;
    _items.push_back(item);
}

void T12SetupScreen::addStepper(const String &label, const String &section, const String &key,
                                int step, int minVal, int maxVal)
{
    T12SetupItem item;
    item.type = T12SetupItem::IntStepper;
    item.label = label;
    item.section = section;
    item.key = key;
    item.step = step;
    item.minVal = minVal;
    item.maxVal = maxVal;
    _items.push_back(item);
}

void T12SetupScreen::addAction(const String &label, std::function<void(T12App &)> callback)
{
    T12SetupItem item;
    item.type = T12SetupItem::Action;
    item.label = label;
    item.onAction = callback;
    _items.push_back(item);
}

void T12SetupScreen::onDraw(T12App &app, M5GFX &lcd)
{
    lcd.fillRect(0, CONTENT_Y, lcd.width(), CONTENT_H, TFT_BLACK);
    lcd.setTextSize(1);

    int y = 32;
    for (size_t i = 0; i < _items.size() && i < 4; ++i)
    {
        auto &it = _items[i];
        lcd.drawRoundRect(10, y, 300, 34, 6, TFT_DARKGREY);
        lcd.setTextColor(TFT_WHITE, TFT_BLACK);
        lcd.setCursor(18, y + 12);
        lcd.print(it.label);

        if (it.type == T12SetupItem::Toggle)
        {
            bool val = app.config.section(it.section.c_str()).getBool(it.key.c_str(), false);
            uint16_t col = val ? TFT_DARKGREEN : TFT_MAROON;
            lcd.fillRoundRect(235, y + 4, 68, 26, 5, col);
            lcd.setTextDatum(MC_DATUM);
            lcd.setTextColor(TFT_WHITE, col);
            lcd.drawString(val ? "ON" : "OFF", 269, y + 17);
            lcd.setTextDatum(TL_DATUM);
        }
        else if (it.type == T12SetupItem::IntStepper)
        {
            int val = app.config.section(it.section.c_str()).getInt(it.key.c_str(), it.minVal);
            lcd.fillRoundRect(195, y + 4, 30, 26, 4, TFT_DARKGREY);
            lcd.fillRoundRect(273, y + 4, 30, 26, 4, TFT_DARKGREY);
            lcd.setTextDatum(MC_DATUM);
            lcd.setTextColor(TFT_WHITE, TFT_DARKGREY);
            lcd.drawString("-", 210, y + 17);
            lcd.drawString("+", 288, y + 17);
            lcd.setTextColor(TFT_CYAN, TFT_BLACK);
            lcd.drawString(String(val), 249, y + 17);
            lcd.setTextDatum(TL_DATUM);
        }
        else if (it.type == T12SetupItem::Action)
        {
            lcd.fillRoundRect(225, y + 4, 78, 26, 5, TFT_NAVY);
            lcd.setTextDatum(MC_DATUM);
            lcd.setTextColor(TFT_WHITE, TFT_NAVY);
            lcd.drawString("Run", 264, y + 17);
            lcd.setTextDatum(TL_DATUM);
        }
        y += 38;
    }

    lcd.fillRoundRect(80, 194, 160, 38, 8, TFT_DARKGREEN);
    lcd.drawRoundRect(80, 194, 160, 38, 8, TFT_WHITE);
    lcd.setTextDatum(MC_DATUM);
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_WHITE, TFT_DARKGREEN);
    lcd.drawString("Save & Back", 160, 213);
    lcd.setTextDatum(TL_DATUM);
}

void T12SetupScreen::onTouch(T12App &app, int x, int y)
{
    int rowY = 32;
    for (size_t i = 0; i < _items.size() && i < 4; ++i)
    {
        if (y >= rowY && y <= rowY + 34)
        {
            auto &it = _items[i];
            auto sec = app.config.section(it.section.c_str());

            if (it.type == T12SetupItem::Toggle && x >= 230)
            {
                bool cur = sec.getBool(it.key.c_str(), false);
                sec.setBool(it.key.c_str(), !cur);
                requestRedraw();
            }
            else if (it.type == T12SetupItem::IntStepper)
            {
                int cur = sec.getInt(it.key.c_str(), it.minVal);
                if (x >= 190 && x <= 228)
                {
                    sec.setInt(it.key.c_str(), max(it.minVal, cur - it.step));
                    requestRedraw();
                }
                else if (x >= 270 && x <= 308)
                {
                    sec.setInt(it.key.c_str(), min(it.maxVal, cur + it.step));
                    requestRedraw();
                }
            }
            else if (it.type == T12SetupItem::Action && x >= 220 && it.onAction)
            {
                it.onAction(app);
                requestRedraw();
            }
            return;
        }
        rowY += 38;
    }

    if (y >= 194 && y <= 232 && x >= 80 && x <= 240)
    {
        app.config.save();
        app.ui.setScreen(_backId, app);
    }
}

/* === T12AppScreen === */

void T12AppScreen::onDraw(T12App &app, M5GFX &lcd)
{
    lcd.fillRect(0, CONTENT_Y, lcd.width(), CONTENT_H, TFT_BLACK);
    drawBody(app, lcd);

    lcd.fillRoundRect(12, 198, 135, 34, 6, TFT_NAVY);
    lcd.drawRoundRect(12, 198, 135, 34, 6, TFT_WHITE);
    lcd.fillRoundRect(173, 198, 135, 34, 6, TFT_DARKCYAN);
    lcd.drawRoundRect(173, 198, 135, 34, 6, TFT_WHITE);

    lcd.setTextDatum(MC_DATUM);
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_WHITE, TFT_NAVY);
    lcd.drawString(_leftLabel, 79, 215);
    lcd.setTextColor(TFT_WHITE, TFT_DARKCYAN);
    lcd.drawString(_rightLabel, 240, 215);
    lcd.setTextDatum(TL_DATUM);
}

void T12AppScreen::onTouch(T12App &app, int x, int y)
{
    if (y >= 198 && y <= 232)
    {
        if (x >= 12 && x <= 147 && !_leftId.isEmpty())
        {
            app.ui.setScreen(_leftId, app);
        }
        else if (x >= 173 && x <= 308 && !_rightId.isEmpty())
        {
            app.ui.setScreen(_rightId, app);
        }
    }
}

/* === T12CustomScreen === */

void T12CustomScreen::onDraw(T12App &app, M5GFX &lcd)
{
    lcd.fillRect(0, CONTENT_Y, lcd.width(), CONTENT_H, TFT_BLACK);
    drawCustom(app, lcd);

    lcd.fillRoundRect(100, 198, 120, 34, 6, TFT_DARKGREY);
    lcd.drawRoundRect(100, 198, 120, 34, 6, TFT_WHITE);
    lcd.setTextDatum(MC_DATUM);
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_WHITE, TFT_DARKGREY);
    lcd.drawString("Back", 160, 215);
    lcd.setTextDatum(TL_DATUM);
}

void T12CustomScreen::onTouch(T12App &app, int x, int y)
{
    if (y >= 198 && y <= 232 && x >= 100 && x <= 220)
    {
        app.ui.setScreen(_backId, app);
    }
}

/* === T12M5UI === */

void T12M5UI::registerScreen(const String &id, T12Screen *screen)
{
    _screens.push_back({id, screen});
}

bool T12M5UI::setScreen(const String &id, T12App &app)
{
    for (auto &entry : _screens)
    {
        if (entry.id == id)
        {
            _current = entry.screen;
            _current->onEnter(app);
            _current->requestRedraw();
            drawStatusBar(app);
            return true;
        }
    }
    return false;
}

void T12M5UI::drawStatusBar(T12App &app)
{
    auto &lcd = M5.Display;
    lcd.fillRect(0, 0, lcd.width(), 24, TFT_NAVY);
    lcd.setTextSize(1);
    lcd.setTextColor(TFT_WHITE, TFT_NAVY);

    lcd.setCursor(6, 8);
    lcd.print(_current ? _current->title() : "T12Iot");

    int bat = M5.Power.getBatteryLevel();
    String status = String(app.storage.isMounted() ? "SD " : "-- ") +
                    String(app.net.isConnected() ? "WiFi " : "Off  ") +
                    String(bat) + "% " + app.net.shortTimeString();

    lcd.setTextDatum(TR_DATUM);
    lcd.drawString(status, lcd.width() - 6, 8);
    lcd.setTextDatum(TL_DATUM);
    _lastBarDraw = millis();
}

void T12M5UI::update(T12App &app)
{
    if (millis() - _lastBarDraw > 5000)
    {
        drawStatusBar(app);
    }

    if (!_current)
        return;

    auto t = M5.Touch.getDetail();
    if (t.wasPressed())
    {
        _current->onTouch(app, t.x, t.y);
    }

    _current->onUpdate(app);

    if (_current->isDirty())
    {
        _current->onDraw(app, M5.Display);
        _current->clearDirty();
    }
}
