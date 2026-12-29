#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <WiFi.h>
#include <time.h>
#include "secrets.h"

// I2C pins labeled on the EIH board (data = 4, clock = 5)
#define I2C_SDA 4
#define I2C_SCL 5

U8G2_SSD1309_128X64_NONAME2_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, I2C_SCL, I2C_SDA);

// NTP server and timezone (Central Time with automatic daylight savings time adjustment)
const char *NTP_SERVER = "pool.ntp.org";
const char *TIMEZONE = "CST6CDT,M3.2.0,M11.1.0";

// Timer to update the clock once per second without using delay()
unsigned long lastClockUpdate = 0;
const unsigned long CLOCK_INTERVAL_MS = 1000;

// Timer to cycle between screens every 5 seconds
unsigned long lastScreenSwitch = 0;
const unsigned long SCREEN_INTERVAL_MS = 5000;
int currentScreen = 0; // 0 = clock, 1 = original message

void connectWiFi()
{
  // Wifi connection initiation message
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 12, "Connecting to WiFi...");
  u8g2.sendBuffer();

  // Wifi mode and connection
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  // Connection in progress indicator
  int dots = 0;
  String dotStr = "";
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
    dotStr += ".";
    dots++;
    if (dots > 20)
    {
      dots = 0;
      dotStr = "";
    }
    u8g2.clearBuffer();
    u8g2.drawStr(0, 12, "Connecting to WiFi...");
    u8g2.drawStr(0, 28, dotStr.c_str());
    u8g2.sendBuffer();
  }

  // Success message
  u8g2.clearBuffer();
  u8g2.drawStr(20, 34, "WiFi connected!");
  u8g2.sendBuffer();
  delay(2000);
  Serial.println("\nWiFi connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}

void drawClockScreen()
{
  // Fills in accurate time, displaying appropriate message if time isn't yet synced
  struct tm timeInfo;
  if (!getLocalTime(&timeInfo))
  {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(0, 32, "Syncing time...");
    u8g2.sendBuffer();
    return;
  }

  // Format time and date
  char timeStr[16];
  char secStr[4];
  char ampmStr[4];
  char dateStr[24];
  strftime(timeStr, sizeof(timeStr), "%I:%M", &timeInfo);
  strftime(secStr, sizeof(secStr), "%S", &timeInfo);
  strftime(ampmStr, sizeof(ampmStr), "%p", &timeInfo);
  strftime(dateStr, sizeof(dateStr), "%a, %b %d, %Y", &timeInfo);

  u8g2.clearBuffer();

  // Large time display
  u8g2.setFont(u8g2_font_logisoso24_tn);
  u8g2.drawStr(0, 34, timeStr);

  // Small seconds stacked above AM/PM
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(75, 20, secStr);
  u8g2.drawStr(75, 34, ampmStr);

  // Date underneath
  u8g2.drawStr(0, 56, dateStr);
  u8g2.sendBuffer();
}

void drawMessageScreen()
{
  // Clear the buffer and write text
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_ncenB14_tr);
  u8g2.drawStr(0, 20, "Go Irish!");
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 38, "Beat Iowa by 20");
  u8g2.drawStr(0, 52, "ESP32-C3 Online");

  // Push buffer to screen
  u8g2.sendBuffer();
}

void setup()
{
  Serial.begin(115200); // start serial monitor for debugging

  // Start the SSD1309 display
  u8g2.begin();

  // Connect to Wi-Fi and configure NTP time first
  connectWiFi();
  configTzTime(TIMEZONE, NTP_SERVER);

  // Draw the first clock frame right away
  lastScreenSwitch = millis();
  drawClockScreen();
}

void loop()
{
  // Switch screens every 5 seconds
  if (millis() - lastScreenSwitch >= SCREEN_INTERVAL_MS)
  {
    lastScreenSwitch = millis();
    currentScreen = (currentScreen + 1) % 2;

    if (currentScreen == 0)
    {
      drawClockScreen();
    }
    else
    {
      drawMessageScreen();
    }
  }

  // Update the clock once every second (only when it's on screen)
  if (currentScreen == 0 && millis() - lastClockUpdate >= CLOCK_INTERVAL_MS)
  {
    lastClockUpdate = millis();
    drawClockScreen();
  }
}