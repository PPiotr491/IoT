/*
 * Zadanie 1 – stany AB (1 = dioda świeci, HIGH; 0 = zgaszona, LOW), spoczynek: 11
 *   obrót w prawo: 11 -> 01 -> 00 -> 10 -> 11  (A zmienia się przed B)
 *   obrót w lewo:  11 -> 10 -> 00 -> 01 -> 11  (B zmienia się przed A)
 *
 * Algorytm: gdy A zmieni się z HIGH na LOW, sprawdź B.
 * B == HIGH -> krok w prawo (+1), B == LOW -> krok w lewo (-1).
 * Liczba takich zboczy A = liczba pozycji, o które obrócono enkoder.
 *
 * Wykres: Arduino IDE -> Tools -> Serial Plotter (9600).
 * B jest przesunięte o 2 w górę, żeby przebiegi na siebie nie nachodziły.
 */

#include <Arduino.h>

#define LED_RED 6
#define LED_BLUE 3

#define ENCODER1 A2
#define ENCODER2 A3

int lastA = HIGH;
int lastB = HIGH;

void plot(int a, int b)
{
    Serial.print("A:");
    Serial.print(a);
    Serial.print(",B:");
    Serial.println(b + 2);
}

void setup()
{
    pinMode(LED_RED, OUTPUT);
    pinMode(LED_BLUE, OUTPUT);
    pinMode(ENCODER1, INPUT_PULLUP);
    pinMode(ENCODER2, INPUT_PULLUP);
    Serial.begin(9600);
}

void loop()
{
    int a = digitalRead(ENCODER1);
    int b = digitalRead(ENCODER2);

    digitalWrite(LED_RED, a);
    digitalWrite(LED_BLUE, b);

    if (a != lastA || b != lastB)
    {
        plot(lastA, lastB);
        plot(a, b);
        lastA = a;
        lastB = b;
    }
}
