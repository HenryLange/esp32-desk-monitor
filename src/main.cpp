#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// 0.96" OLED dimensions (this version is being tested with the smaller screen given by ND's EIH)
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// I2C pins labeled on the EIH board (data = 4, clock = 5)
#define I2C_SDA 4
#define I2C_SCL 5

// Set up the OLED object over I2C (-1 = no dedicated reset pin)
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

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

void loop()
{
  // Nothing needed here yet
}