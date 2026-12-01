#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include <Wire.h>
#include <avr/interrupt.h>
#include <stdio.h>
#include <util/atomic.h>

const uint8_t ENCODER_A = A2;
const uint8_t ENCODER_B = A3;
const uint8_t SELECT_BUTTON = 2;
const unsigned long ENCODER_DEBOUNCE_MS = 100;
const unsigned long BUTTON_DEBOUNCE_MS = 30;
const uint8_t BRIGHTNESS_STEP = 15;

LiquidCrystal_I2C lcd(0x27, 16, 2);

struct Channel
{
    uint8_t pin;
    const char *name;
    char initial;
    uint8_t brightness;
    bool enabled;
};

Channel channels[] = {
    {6, "Czerwony", 'R', 255, false},
    {5, "Zielony", 'G', 255, false},
    {3, "Niebieski", 'B', 255, false}
};

const uint8_t MENU_COUNT = 2 * (sizeof(channels) / sizeof(channels[0]));
uint8_t selectedItem = 0;
uint8_t firstVisibleItem = 0;
bool editingBrightness = false;

int previousA = HIGH;
unsigned long lastEncoderStep = 0;
volatile int pendingSteps = 0;

int previousButtonReading = HIGH;
int stableButtonState = HIGH;
unsigned long lastButtonChange = 0;

ISR(PCINT1_vect)
{
    int currentA = digitalRead(ENCODER_A);
    bool fallingEdge = previousA == HIGH && currentA == LOW;
    previousA = currentA;

    unsigned long now = millis();
    if (fallingEdge && now - lastEncoderStep >= ENCODER_DEBOUNCE_MS)
    {
        lastEncoderStep = now;
        if (digitalRead(ENCODER_B) == HIGH)
        {
            ++pendingSteps;
        }
        else
        {
            --pendingSteps;
        }
    }
}

bool buttonPressed()
{
    unsigned long now = millis();
    int reading = digitalRead(SELECT_BUTTON);

    if (reading != previousButtonReading)
    {
        previousButtonReading = reading;
        lastButtonChange = now;
    }

    if (reading != stableButtonState && now - lastButtonChange >= BUTTON_DEBOUNCE_MS)
    {
        stableButtonState = reading;
        return stableButtonState == LOW;
    }

    return false;
}

void printMenuRow(uint8_t row, uint8_t item)
{
    const Channel &channel = channels[item / 2];
    char marker = item == selectedItem ? '>' : ' ';
    char line[17];

    if (item % 2 == 0)
    {
        snprintf(line, sizeof(line), "%c%-10s: %3s", marker, channel.name,
                 channel.enabled ? "ON" : "OFF");
    }
    else
    {
        snprintf(line, sizeof(line), "%cJasnosc %c: %3u ", marker,
                 channel.initial, static_cast<unsigned int>(channel.brightness));
    }

    lcd.setCursor(0, row);
    lcd.print(line);
}

void updateDisplay()
{
    if (editingBrightness)
    {
        const Channel &channel = channels[selectedItem / 2];
        char line[17];
        snprintf(line, sizeof(line), "Jasnosc %-8s", channel.name);
        lcd.setCursor(0, 0);
        lcd.print(line);
        snprintf(line, sizeof(line), "PWM %3u D2: OK  ",
                 static_cast<unsigned int>(channel.brightness));
        lcd.setCursor(0, 1);
        lcd.print(line);
        return;
    }

    printMenuRow(0, firstVisibleItem);
    printMenuRow(1, firstVisibleItem + 1);
}

void setup()
{
    for (const Channel &channel : channels)
    {
        pinMode(channel.pin, OUTPUT);
        analogWrite(channel.pin, 0);
    }
    pinMode(SELECT_BUTTON, INPUT_PULLUP);
    pinMode(ENCODER_A, INPUT_PULLUP);
    pinMode(ENCODER_B, INPUT_PULLUP);
    lcd.init();
    lcd.backlight();
    updateDisplay();
    PCMSK1 |= _BV(PCINT10);
    PCIFR = _BV(PCIF1);
    previousA = digitalRead(ENCODER_A);
    PCICR |= _BV(PCIE1);
}

void loop()
{
    int movement;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        movement = pendingSteps;
        pendingSteps = 0;
    }

    bool displayChanged = false;
    if (movement != 0)
    {
        if (editingBrightness)
        {
            Channel &channel = channels[selectedItem / 2];
            int brightness = channel.brightness + movement * BRIGHTNESS_STEP;
            channel.brightness = constrain(brightness, 1, 255);
            analogWrite(channel.pin, channel.enabled ? channel.brightness : 0);
        }
        else
        {
            selectedItem = constrain(selectedItem + movement, 0, MENU_COUNT - 1);
            if (selectedItem < firstVisibleItem)
            {
                firstVisibleItem = selectedItem;
            }
            else if (selectedItem > firstVisibleItem + 1)
            {
                firstVisibleItem = selectedItem - 1;
            }
        }
        displayChanged = true;
    }

    if (buttonPressed())
    {
        if (selectedItem % 2 == 0)
        {
            Channel &channel = channels[selectedItem / 2];
            channel.enabled = !channel.enabled;
            analogWrite(channel.pin, channel.enabled ? channel.brightness : 0);
        }
        else
        {
            editingBrightness = !editingBrightness;
        }
        displayChanged = true;
    }

    if (displayChanged)
    {
        updateDisplay();
    }
}
