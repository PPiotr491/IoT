# Laboratorium 5 — przerwania i enkoder

Lista obejmuje dwa zadania. Każde jest osobnym szkicem dla Arduino Uno. Otwórz
odpowiedni plik `.ino` w Arduino IDE i wgrywaj po jednym zadaniu. W PlatformIO
ustaw odpowiednio `src_dir = l5/zad1` lub `src_dir = l5/zad2` w sekcji
`[platformio]`, przy konfiguracji płytki `uno` z frameworkiem `arduino`.
Do zadania 2 potrzebna jest biblioteka `LiquidCrystal_I2C`, tak jak
w poprzednim laboratorium. W PlatformIO ustaw
`lib_deps = marcoschwartz/LiquidCrystal_I2C@1.1.2`.

| Element | Pin Arduino Uno |
| --- | --- |
| Enkoder A i B | A2 i A3, wspólne wyprowadzenie do GND |
| Kanały LED R, G i B | D6, D5 i D3, przez rezystory ograniczające prąd |
| Czerwony przycisk wyboru | D2, przycisk między D2 a GND |
| LCD I2C 16×2 | SDA → A4, SCL → A5, VCC → 5 V, GND → GND |

Adres LCD w szkicu to `0x27`. Sterowanie LED zakłada, że stan `HIGH` zapala
diodę, zgodnie z przykładem laboratoryjnym.

## Zadanie 1 — odczyt sygnałów enkodera

Szkic [zad1](zad1/zad1.ino) pokazuje oba sygnały jak kod 3 z instrukcji.
Czerwona dioda pokazuje A, a niebieska B. Zapalona dioda oznacza `1` (`HIGH`).
Dodatkowo Monitor portu szeregowego przy `115200` pokazuje zmiany jako pary
`A B`. Po wgraniu obróć pokrętło bardzo powoli o jeden ząbek w każdą stronę,
zaczynając od pozycji spoczynkowej.

Teoretyczny przebieg według instrukcji

| Obrót | Kolejne pary `AB` | Który sygnał pierwszy spada do `0` |
| --- | --- | --- |
| W prawo | `11 → 01 → 00 → 10 → 11` | A |
| W lewo | `11 → 10 → 00 → 01 → 11` | B |

Zapisz lub narysuj rzeczywisty przebieg z zestawu osobno dla każdego kierunku.
Drgania styków mogą dać dodatkowe przejścia w zapisie z monitora.

W obu cyklach A raz przechodzi z `1` na `0`. W tym momencie odczytaj B.
Jeśli B jest równe `1`, zalicz krok w prawo (`11 → 01`). Jeśli B jest
równe `0`, zalicz krok w lewo (`10 → 00`). Suma kroków ze znakiem daje
zmianę pozycji względem startu. Tak działa kod 4 z instrukcji i szkic zadania 2.

## Zadanie 2 — sterowanie RGB z menu LCD

Szkic [zad2](zad2/zad2.ino) pokazuje dwie kolejne pozycje menu naraz.
Obracanie enkodera przesuwa wskaźnik `>`, a kliknięcie przyciskiem D2 wybiera
pozycję. Każdy kolor ma dwie pozycje.

- Nazwa koloru przełącza `ON` / `OFF`. Wszystkie kanały startują w stanie `OFF`.
- `Jasnosc R`, `Jasnosc G` lub `Jasnosc B` otwiera regulację PWM w zakresie
  1–255. Obrót zmienia nastawę, a kolejne kliknięcie wraca do menu. Przy
  włączonym kanale efekt widać od razu. Przy wyłączonym kanale wartość zostaje
  użyta po ponownym włączeniu.

Zmiana stanu A na pinie A2 zgłasza przerwanie `PCINT10`, które uruchamia
`ISR(PCINT1_vect)`. Procedura zalicza krok przy przejściu A z `HIGH` na
`LOW`. Wtedy odczytuje B i dodaje do `pendingSteps` jeden krok w prawo
(`+1`) albo w lewo (`-1`). Filtr 100 ms ogranicza wpływ drgań styków.
Kręć umiarkowanie, bo przy szybszym obrocie filtr może pominąć część kroków.
Jeśli kierunki wypadają odwrotnie od tabeli, zamień miejscami przewody A i B.

`loop()` pobiera licznik i zeruje go w `ATOMIC_BLOCK`, żeby przerwanie nie
mogło dopisać kroku pomiędzy tymi operacjami. Potem przesuwa kursor albo
zmienia jasność i aktualizuje LCD.
`Channel` przechowuje pin, nazwę, jasność i stan włączenia danego koloru.
`selectedItem / 2` wybiera kolor, bo każdy zajmuje dwa miejsca w menu.
Kliknięcie D2 jest wykrywane przez `buttonPressed()` po 30 ms stabilnego
odczytu.
