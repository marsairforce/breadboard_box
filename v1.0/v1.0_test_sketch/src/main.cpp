#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Pin Assignments
const int PIN_BUZZER = 3;

const int PIN_BTN1 = 4;
const int PIN_BTN2 = 5;
const int PIN_BTN3 = 6;
const int PIN_BTN4 = 7;

// The LCD is attached to the I2C bus. SDA and SCL are A4 and A5 on the Arduino Uno.
//  But we do not need to define these, just know we connect
//  LCD SDA to A4
//  LCD SCL to A5

// Initialize PCF8574 I2C LCD (Address 0x27, 20 columns, 4 rows)
// Note: If 0x27 displays nothing/blocks, change address to 0x3F.
LiquidCrystal_I2C lcd(0x3F, 20, 4);

void setup()
{
  pinMode(PIN_BUZZER, OUTPUT);

  pinMode(PIN_BTN1, INPUT_PULLUP);
  pinMode(PIN_BTN2, INPUT_PULLUP);
  pinMode(PIN_BTN3, INPUT_PULLUP);
  pinMode(PIN_BTN4, INPUT_PULLUP);

  Wire.begin();
  lcd.init();      // Use init() instead of begin()
  lcd.backlight(); // Turn on backlight power
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("HW Test Sketch");

  tone(PIN_BUZZER, 2000, 100);
}

void loop()
{
  // Check Pushbuttons
  if (digitalRead(PIN_BTN1) == LOW)
  {
    tone(PIN_BUZZER, 440, 15);
    lcd.setCursor(0, 2);
    lcd.print("Pressed: Button 1 ");
    while (digitalRead(PIN_BTN1) == LOW)
    {
      delay(10);
    }
  }
  else if (digitalRead(PIN_BTN2) == LOW)
  {
    tone(PIN_BUZZER, 880, 15);
    lcd.setCursor(0, 2);
    lcd.print("Pressed: Button 2 ");
    while (digitalRead(PIN_BTN2) == LOW)
    {
      delay(10);
    }
  }
  else if (digitalRead(PIN_BTN3) == LOW)
  {
    tone(PIN_BUZZER, 1200, 15);
    lcd.setCursor(0, 2);
    lcd.print("Pressed: Button 3 ");
    while (digitalRead(PIN_BTN3) == LOW)
    {
      delay(10);
    }
  }
  else if (digitalRead(PIN_BTN4) == LOW)
  {
    tone(PIN_BUZZER, 1600, 15);
    lcd.setCursor(0, 2);
    lcd.print("Pressed: Button 4 ");
    while (digitalRead(PIN_BTN4) == LOW)
    {
      delay(10);
    }
  }
  else
  {
    lcd.setCursor(0, 2);
    lcd.print("                  ");
  }
}
