#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_LiquidCrystal.h>
#include <RTClib.h>

// Pin Assignments
const int PIN_74HC148_GS = 2; // Interrupt Pin from 74HC148 /GS pin
const int PIN_BUZZER = 3;

// 74HC148 Address Output Pins
const int PIN_148_A0 = 4;
const int PIN_148_A1 = 5;
const int PIN_148_A2 = 6;

// Encoder Pins (Moved DT from Pin 12 to A2 to clear SPI MISO)
const int PIN_ENC_CLK = 8;
const int PIN_ENC_DT = A2;
const int PIN_ENC_SW = A0;

// 74HC138 Decoder Address & Enable Pins
const int PIN_DEC_A0 = 9;
const int PIN_DEC_A1 = 10;
const int PIN_DEC_A2 = A1;
const int PIN_DEC_EN = A3; // Connect to 74HC138 Active-LOW Enable (E1 or E2)

// Decoder Channel Assignments
const uint8_t CH_LED_LATCH = 0; // Y0 -> 595 RCLK (LEDs)
const uint8_t CH_SW_LATCH = 1;  // Y1 -> 595 RCLK (Switches)

// I2C Devices (SDA = A4, SCL = A5)
Adafruit_LiquidCrystal lcd(0);
RTC_DS1307 rtc;
const uint8_t EEPROM_I2C_ADDR = 0x50; // 24C64 with A0=GND, A1=GND, A2=GND

volatile bool systemInterrupt = false;
int lastClkState = HIGH;
unsigned long lastRtcUpdate = 0;

void switchISR()
{
    systemInterrupt = true;
}

// Write a single byte to 24C64 using 16-bit address
void writeEEPROM(uint16_t memAddress, uint8_t data)
{
    Wire.beginTransmission(EEPROM_I2C_ADDR);
    Wire.write((uint8_t)(memAddress >> 8));   // MSB
    Wire.write((uint8_t)(memAddress & 0xFF)); // LSB
    Wire.write(data);
    Wire.endTransmission();
    delay(5); // 24C64 write cycle time (~5ms)
}

// Read a single byte from 24C64 using 16-bit address
uint8_t readEEPROM(uint16_t memAddress)
{
    uint8_t data = 0xFF;
    Wire.beginTransmission(EEPROM_I2C_ADDR);
    Wire.write((uint8_t)(memAddress >> 8));   // MSB
    Wire.write((uint8_t)(memAddress & 0xFF)); // LSB
    Wire.endTransmission();

    Wire.requestFrom(EEPROM_I2C_ADDR, (uint8_t)1);
    if (Wire.available())
    {
        data = Wire.read();
    }
    return data;
}

// Select address while decoder is disabled, then pulse enable
void pulseDecoderLatch(uint8_t channel)
{
    // 1. Set Address while Enable is HIGH (All Y outputs forced HIGH)
    digitalWrite(PIN_DEC_A0, (channel & 0x01) ? HIGH : LOW);
    digitalWrite(PIN_DEC_A1, (channel & 0x02) ? HIGH : LOW);
    digitalWrite(PIN_DEC_A2, (channel & 0x04) ? HIGH : LOW);
    delayMicroseconds(1);

    // 2. Pulse Active-LOW Enable pin
    digitalWrite(PIN_DEC_EN, LOW); // Selected Y output goes LOW
    delayMicroseconds(5);
    digitalWrite(PIN_DEC_EN, HIGH); // Selected Y output goes HIGH (Rising edge latches 595)
    delayMicroseconds(1);
}

void writeLED595(uint8_t value)
{
    SPI.transfer(value);
    pulseDecoderLatch(CH_LED_LATCH);
}

void writeSwitch595(uint8_t value)
{
    SPI.transfer(value);
    pulseDecoderLatch(CH_SW_LATCH);
}

// Reads the 148 address only when stable to prevent reading mid-bounce
uint8_t read148Channel()
{
    delayMicroseconds(50); // Allow hardware outputs to settle

    uint8_t read1 = (!digitalRead(PIN_148_A2) << 2) |
                    (!digitalRead(PIN_148_A1) << 1) |
                    (!digitalRead(PIN_148_A0));

    delayMicroseconds(50); // Double-check after 50us to filter contact bounce

    uint8_t read2 = (!digitalRead(PIN_148_A2) << 2) |
                    (!digitalRead(PIN_148_A1) << 1) |
                    (!digitalRead(PIN_148_A0));

    if (read1 == read2)
    {
        return read1;
    }
    return 0xFF; // Signal an unstable/invalid state
}

int scanSwitchPanel()
{
    int found = -1;

    for (int i = 0; i < 8; i++)
    {
        writeSwitch595(1 << i);
        delayMicroseconds(50); // Allow transistor to switch and lines to settle

        // Check if Signal 7 on 74HC148 is driving the trigger
        if (digitalRead(PIN_74HC148_GS) == LOW && read148Channel() == 7)
        {
            found = i;
            break;
        }
    }

    return found;
}

void handleButtonPress(int btnNum, int targetChannel, int freq)
{
    tone(PIN_BUZZER, freq, 40);
    lcd.setCursor(0, 1);
    lcd.print("Btn ");
    lcd.print(btnNum);
    lcd.print(" Pressed   ");

    // Wait until this specific button channel is released
    unsigned long timeout = millis();
    while (digitalRead(PIN_74HC148_GS) == LOW && read148Channel() == targetChannel)
    {
        delay(10);
        if (millis() - timeout > 2000)
        {
            break; // Timeout safeguard
        }
    }
}

void displayTime()
{
    DateTime now = rtc.now();
    char buf[12];
    snprintf(buf, sizeof(buf), "%02d:%02d:%02d   ", now.hour(), now.minute(), now.second());
    lcd.setCursor(0, 0);
    lcd.print(buf);
}

void setup()
{
    pinMode(PIN_BUZZER, OUTPUT);

    pinMode(PIN_148_A0, INPUT);
    pinMode(PIN_148_A1, INPUT);
    pinMode(PIN_148_A2, INPUT);
    pinMode(PIN_74HC148_GS, INPUT_PULLUP);

    pinMode(PIN_ENC_CLK, INPUT_PULLUP);
    pinMode(PIN_ENC_DT, INPUT_PULLUP);
    pinMode(PIN_ENC_SW, INPUT_PULLUP);

    pinMode(PIN_DEC_A0, OUTPUT);
    pinMode(PIN_DEC_A1, OUTPUT);
    pinMode(PIN_DEC_A2, OUTPUT);

    // Configure Enable Pin (HIGH = Decoder Disabled, outputs HIGH)
    pinMode(PIN_DEC_EN, OUTPUT);
    digitalWrite(PIN_DEC_EN, HIGH);

    SPI.begin();

    lcd.begin(20, 4);
    lcd.clear();

    Wire.begin();
    if (!rtc.begin())
    {
        lcd.setCursor(0, 0);
        lcd.print("RTC Not Found!");
    }
    else if (!rtc.isrunning())
    {
        // Adjust RTC to compile date/time if oscillator stopped
        rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }

    writeSwitch595(0xFF);
    writeLED595(0x00);

    lastClkState = digitalRead(PIN_ENC_CLK);

    // 74HC148 /GS pin drops LOW on active input trigger
    attachInterrupt(digitalPinToInterrupt(PIN_74HC148_GS), switchISR, FALLING);
    tone(PIN_BUZZER, 2000, 100);
}

int led_map = 0;

void loop()
{
    static int encoderPos = 0;
    static unsigned long lastEncBtnPress = 0;

    // Non-blocking RTC update every second on line 0
    if (millis() - lastRtcUpdate >= 1000)
    {
        lastRtcUpdate = millis();
        displayTime();
    }

    if (systemInterrupt)
    {
        noInterrupts();
        systemInterrupt = false;
        interrupts();

        // Small debounce to let 148 outputs settle after GS drops
        delayMicroseconds(20);

        if (digitalRead(PIN_74HC148_GS) == LOW)
        {
            uint8_t channel = read148Channel();

            if (channel == 7)
            {
                // Input 7: Handle Switch Matrix
                int key = scanSwitchPanel();

                // Restore 595 outputs to all HIGH for next interrupt detection
                writeSwitch595(0xFF);
                delayMicroseconds(50);

                // CLEAR ANY PENDING INTERRUPTS GENERATED DURING SCANNING (Arduino Uno / ATmega328P)
                EIFR = (1 << INTF0); // Clears pending interrupt on Pin 2 (INT0)

                lcd.setCursor(0, 3);
                lcd.print("595 Switch: ");

                if (key >= 0)
                {
                    lcd.print(key);
                    lcd.print("   ");
                    tone(PIN_BUZZER, 2500, 40);

                    led_map ^= (1 << key);
                    writeLED595(led_map);

                    unsigned long timeout = millis();
                    while (digitalRead(PIN_74HC148_GS) == LOW && read148Channel() == 7)
                    {
                        delay(10);
                        if (millis() - timeout > 2000)
                        {
                            break;
                        }
                    }
                }
                else
                {
                    lcd.print("None ");
                }
            }
            else if (channel == 6)
            {
                handleButtonPress(1, 6, 1000);
            }
            else if (channel == 5)
            {
                handleButtonPress(2, 5, 1200);
            }
            else if (channel == 4)
            {
                handleButtonPress(3, 4, 1400);
            }
            else if (channel == 3)
            {
                handleButtonPress(4, 3, 1600);
            }
        }
    }

    if (digitalRead(PIN_ENC_SW) == LOW && (millis() - lastEncBtnPress > 200))
    {
        lastEncBtnPress = millis();
        lcd.setCursor(0, 2);
        lcd.print("Enc Btn Pressed! ");
        tone(PIN_BUZZER, 2200, 40);

        while (digitalRead(PIN_ENC_SW) == LOW)
        {
            delay(10);
        }
    }

    int currentClkState = digitalRead(PIN_ENC_CLK);
    if (currentClkState != lastClkState)
    {
        if (digitalRead(PIN_ENC_DT) != currentClkState)
        {
            encoderPos++;
        }
        else
        {
            encoderPos--;
        }

        lcd.setCursor(0, 2);
        lcd.print("Enc Pos: ");
        lcd.print(encoderPos);
        lcd.print("      ");
        tone(PIN_BUZZER, 1800, 15);

        lastClkState = currentClkState;
    }
}
