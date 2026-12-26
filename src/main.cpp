#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <time.h>
#include "secrets.h"

// 0.96" OLED dimensions (this version is being tested with the smaller screen given by ND's EIH)
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// I2C pins labeled on the EIH board (data = 4, clock = 5)
#define I2C_SDA 4
#define I2C_SCL 5

// Set up the OLED object over I2C (-1 = no dedicated reset pin)
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// NTP server and timezone (Central Time with automatic daylight savings time adjustment)
const char* NTP_SERVER = "pool.ntp.org";
const char* TIMEZONE   = "CST6CDT,M3.2.0,M11.1.0";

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
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Connecting to WiFi...");
  display.display();

  // Wifi mode and connection 
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  // Connection in progress indicator
  int dots = 0;
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
    display.print(".");
    display.display();
    dots++;
    if (dots > 24)
    {
      dots = 0;
      display.clearDisplay();
      display.setCursor(0, 0);
      display.println("Still connecting...");
      display.display();
    }
  }

  // Success message
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(20, 30);
  display.println("WiFi connected!");
  display.display();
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
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(0, 24);
    display.println("Syncing time...");
    display.display();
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

  display.clearDisplay();

  // Large time display
  display.setTextSize(3);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 10);
  display.print(timeStr);

  // Small seconds stacked above AM/PM
  display.setTextSize(1);
  display.setCursor(98, 10);
  display.print(secStr);

  // Small AM/PM next to the time
  display.setTextSize(1);
  display.setCursor(98, 24);
  display.print(ampmStr);

  // Date underneath
  display.setTextSize(1);
  display.setCursor(0, 48);
  display.print(dateStr);

  display.display();
}

void drawMessageScreen()
{
  // Clear the buffer and write text
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 6);
  display.println("Go Irish!");

  display.setTextSize(1);
  display.setCursor(0, 27);
  display.println("Beat Iowa by 20");

  display.setCursor(0, 40);
  display.println("ESP32-C3 Online");

  // Push buffer to screen
  display.display();
}

void setup()
{
  Serial.begin(115200); // start serial monitor for debugging

  // hook up I2C to the OLED pins
  Wire.begin(I2C_SDA, I2C_SCL);

  // start OLED at default I2C address 0x3C
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
  {
    Serial.println("SSD1306 allocation failed");
    while (1)
      ; // Pause here with an infinite loop if the screen isn't detected
  }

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