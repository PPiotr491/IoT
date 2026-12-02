#include <Arduino.h>

const uint8_t ENCODER_A = A2;
const uint8_t ENCODER_B = A3;
const uint8_t LED_RED = 6;
const uint8_t LED_BLUE = 3;

int previousA = -1;
int previousB = -1;

void setup()
{
    pinMode(ENCODER_A, INPUT_PULLUP);
    pinMode(ENCODER_B, INPUT_PULLUP);
    pinMode(LED_RED, OUTPUT);
    pinMode(LED_BLUE, OUTPUT);
    Serial.begin(115200);
    Serial.println(F("A2 A3"));
}

void loop()
{
    int stateA = digitalRead(ENCODER_A);
    int stateB = digitalRead(ENCODER_B);

    digitalWrite(LED_RED, stateA);
    digitalWrite(LED_BLUE, stateB);

    if (stateA != previousA || stateB != previousB)
    {
        Serial.print(stateA);
        Serial.print(' ');
        Serial.println(stateB);
        previousA = stateA;
        previousB = stateB;
    }
}
