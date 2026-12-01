#include <Arduino.h>
#include <M5Unified.h>

#include "T12Config.h"

T12Config appConfig;

// Touch button coordinates for startup prompt
constexpr int BTN_Y = 170;
constexpr int BTN_H = 50;
constexpr int UPGRADE_X = 15, UPGRADE_W = 135;
constexpr int SKIP_X = 170, SKIP_W = 135;

constexpr const char *APP_NAME = "BasicApp";
constexpr const char *FW_VERSION = "1.0.0";

void drawScreen(const char *title, const char *subtitle, int progress = -1)
{
  auto &lcd = M5.Display;
  lcd.fillScreen(TFT_BLACK);

  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.setTextSize(2);
  lcd.setCursor(12, 12);
  lcd.printf("Core2 App v%s", FW_VERSION);

  lcd.setTextColor(TFT_CYAN, TFT_BLACK);
  lcd.setCursor(12, 50);
  lcd.println(title);

  lcd.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  lcd.setTextSize(1);
  lcd.setCursor(12, 82);
  lcd.println(subtitle);

  if (progress >= 0)
  {
    int barX = 12, barY = 115, barW = lcd.width() - 24, barH = 26;
    lcd.drawRect(barX, barY, barW, barH, TFT_WHITE);
    int fillW = ((barW - 4) * progress) / 100;
    lcd.fillRect(barX + 2, barY + 2, fillW, barH - 4, TFT_GREEN);

    lcd.setTextSize(2);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    lcd.setCursor(12, 152);
    lcd.printf("Downloading: %d%%", progress);
  }
}

void setupSensors()
{
  appConfig.begin();
  auto sensors = appConfig.section("sensors");
  uint32_t interval = sensors.getUInt("sample_interval_sec", 10);
  sensors.setUInt("sample_interval_sec", 30);
  appConfig.save();
}

void setup()
{
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.begin(115200);

  drawScreen("Starting app...", WIFI_SSID);

  setupSensors();

  // Normal application startup
  drawScreen("Main App Running", "Reset Core2 to re-check updates");
}

void loop()
{
  M5.update();
  // Your normal Core2 application loop goes here
}
