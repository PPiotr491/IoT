#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include <util/atomic.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

#define LED_RED 6
#define LED_GREEN 5
#define LED_BLUE 3

#define ENCODER1 A2
#define ENCODER2 A3

#define RED_BUTTON 2

#define DEBOUNCE_PERIOD 100UL
#define BRIGHTNESS_STEP 15

struct Color {
    const char *name;
    char letter;
    int pin;
    bool on;
    int brightness;
};

Color colors[] = {
    {"Czerwony", 'R', LED_RED, false, 255},
    {"Zielony", 'G', LED_GREEN, false, 255},
    {"Niebieski", 'B', LED_BLUE, false, 255},
};
const int colorCount = sizeof(colors) / sizeof(colors[0]);

// pozycje 0..colorCount-1 zapalają / gaszą kolor, kolejne ustawiają jego jasność
const int menuSize = 2 * colorCount;

int selected = 0;
int firstVisible = 0;
bool editing = false;

volatile int encoder1 = HIGH;
volatile int encoder2 = HIGH;
volatile unsigned long encoderTimestamp = 0UL;
volatile unsigned long buttonTimestamp = 0UL;

unsigned long lastEncoderChange = 0UL;
unsigned long previousButtonTimestamp = 0UL;

ISR(PCINT1_vect) {
    encoder1 = digitalRead(ENCODER1);
    encoder2 = digitalRead(ENCODER2);
    encoderTimestamp = millis();
}

void buttonAction() {
    buttonTimestamp = millis();
}

void updateLed(Color &color) {
    analogWrite(color.pin, color.on ? color.brightness : 0);
}

void printMenu() {
    char buffer[40];

    for (int row = 0; row < 2; row++) {
        int item = firstVisible + row;
        char marker = ' ';

        if (item == selected) {
            marker = editing ? '*' : '>';
        }

        if (item < colorCount) {
            Color &color = colors[item];
            sprintf(buffer, "%c%-10s %-4s", marker, color.name, color.on ? "ON" : "OFF");
        } else {
            Color &color = colors[item - colorCount];
            sprintf(buffer, "%cJasnosc %c %3d  ", marker, color.letter, color.brightness);
        }

        lcd.setCursor(0, row);
        lcd.print(buffer);
    }
}

void changeBrightness(Color &color, bool right) {
    if (right && color.brightness < 255) {
        color.brightness += BRIGHTNESS_STEP;
    } else if (!right && color.brightness > 0) {
        color.brightness -= BRIGHTNESS_STEP;
    }
    updateLed(color);
}

void moveSelection(bool right) {
    if (right && selected < menuSize - 1) {
        selected++;
    } else if (!right && selected > 0) {
        selected--;
    }

    if (selected < firstVisible) {
        firstVisible = selected;
    } else if (selected > firstVisible + 1) {
        firstVisible = selected - 1;
    }
}

void select() {
    if (selected < colorCount) {
        colors[selected].on = !colors[selected].on;
        updateLed(colors[selected]);
    } else {
        editing = !editing;
    }
}

void setup() {
    for (int i = 0; i < colorCount; i++) {
        pinMode(colors[i].pin, OUTPUT);
        updateLed(colors[i]);
    }

    pinMode(ENCODER1, INPUT_PULLUP);
    pinMode(ENCODER2, INPUT_PULLUP);
    pinMode(RED_BUTTON, INPUT_PULLUP);

    lcd.init();
    lcd.clear();
    lcd.backlight();
    printMenu();

    PCICR |= (1 << PCIE1);
    PCMSK1 |= (1 << PCINT10);

    attachInterrupt(digitalPinToInterrupt(RED_BUTTON), buttonAction, FALLING);
}

void loop() {
    int en1;
    int en2;
    unsigned long encoderTime;
    unsigned long buttonTime;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        en1 = encoder1;
        en2 = encoder2;
        encoderTime = encoderTimestamp;
        buttonTime = buttonTimestamp;
    }

    if (en1 == LOW && encoderTime > lastEncoderChange + DEBOUNCE_PERIOD) {
        bool right = en2 == HIGH;

        if (editing) {
            changeBrightness(colors[selected - colorCount], right);
        } else {
            moveSelection(right);
        }

        lastEncoderChange = encoderTime;
        printMenu();
    }

    if (buttonTime != previousButtonTimestamp && millis() > buttonTime + DEBOUNCE_PERIOD) {
        if (digitalRead(RED_BUTTON) == LOW) {
            select();
            printMenu();
        }
        previousButtonTimestamp = buttonTime;
    }
}
