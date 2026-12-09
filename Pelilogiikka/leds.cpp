#include <Arduino.h> // Arduinon perusfunktiot (pinMode, digitalWrite jne.)
#include "leds.h" // Ledien funktioiden esittelyt (initLeds, setLed, clearAllLeds, setAllLeds)

// Määritellään LEDien pinnit Arduinossa
#define LED0 7 // LED 0 on kytketty pinniin 7
#define LED1 5 // LED 1 on kytketty pinniin 5
#define LED2 4 // LED 2 on kytketty pinniin 4
#define LED3 3 // LED 3 on kytketty pinniin 3


// Alustaa LEDit käyttöä varten
void initLeds(void) // Funktio ei ota parametreja eikä palauta mitään
{ // Funktion alku
    // Asetetaan LEDien pinnit ulostuloiksi
    pinMode(LED0, OUTPUT); // Pinni 7 ulostuloksi
    pinMode(LED1, OUTPUT); // Pinni 5 ulostuloksi
    pinMode(LED2, OUTPUT); // Pinni 4 ulostuloksi
    pinMode(LED3, OUTPUT); // Pinni 3 ulostuloksi

    // Varmistetaan, että kaikki LEDit ovat aluksi sammuksissa
    clearAllLeds(); // Kutsutaan funktiota, joka sammuttaa kaikki ledit
} // Funktion loppu


// Sytyttää halutun LEDin
// ledNumber voi olla 0, 1, 2 tai 3
void setLed(int ledNumber) // ledNumber kertoo, mikä ledi sytytetään
{ // Funktion alku
    // Sammutetaan ensin kaikki LEDit
    clearAllLeds(); // Näin vain yksi ledi palaa kerrallaan

    // Tarkistetaan mikä LED halutaan sytyttää
    switch (ledNumber) // Valitaan toiminto ledNumber-arvon mukaan
    { // Switch-rakenteen alku
        case 0: // Jos ledNumber on 0
            digitalWrite(LED0, HIGH); // Sytytetään LED 0 (pinni 7 korkeaksi)
            break; // Poistutaan switchistä

        case 1: // Jos ledNumber on 1
            digitalWrite(LED1, HIGH); // Sytytetään LED 1 (pinni 5 korkeaksi)
            break; // Poistutaan switchistä

        case 2: // Jos ledNumber on 2
            digitalWrite(LED2, HIGH); // Sytytetään LED 2 (pinni 4 korkeaksi)
            break; // Poistutaan switchistä

        case 3: // Jos ledNumber on 3
            digitalWrite(LED3, HIGH); // Sytytetään LED 3 (pinni 3 korkeaksi)
            break; // Poistutaan switchistä
    } // Switch-rakenteen loppu (muilla arvoilla ei sytytetä mitään)
} // Funktion loppu


// Sammuttaa kaikki LEDit
void clearAllLeds(void) // Funktio ei ota parametreja eikä palauta mitään
{ // Funktion alku
    digitalWrite(LED0, LOW); // Sammutetaan LED 0
    digitalWrite(LED1, LOW); // Sammutetaan LED 1
    digitalWrite(LED2, LOW); // Sammutetaan LED 2
    digitalWrite(LED3, LOW); // Sammutetaan LED 3
} // Funktion loppu


// Sytyttää kaikki LEDit
void setAllLeds(void) // Funktio ei ota parametreja eikä palauta mitään
{ // Funktion alku
    digitalWrite(LED0, HIGH); // Sytytetään LED 0
    digitalWrite(LED1, HIGH); // Sytytetään LED 1
    digitalWrite(LED2, HIGH); // Sytytetään LED 2
    digitalWrite(LED3, HIGH); // Sytytetään LED 3
} // Funktion loppu


// Asettaa ledit bittikuvion mukaan: bitti 0 = LED 0, bitti 1 = LED 1, bitti 2 = LED 2, bitti 3 = LED 3
// (1 = ledi palaa, 0 = ledi on sammuksissa). Funktio on vain tämän tiedoston käytössä (static).
static void setLedPattern(byte pattern) // pattern on bittikuvio, esim. 0b0101 sytyttää ledit 0 ja 2
{ // Funktion alku
    digitalWrite(LED0, (pattern & 0b0001) ? HIGH : LOW); // Bitti 0 ohjaa LED 0:aa
    digitalWrite(LED1, (pattern & 0b0010) ? HIGH : LOW); // Bitti 1 ohjaa LED 1:tä
    digitalWrite(LED2, (pattern & 0b0100) ? HIGH : LOW); // Bitti 2 ohjaa LED 2:ta
    digitalWrite(LED3, (pattern & 0b1000) ? HIGH : LOW); // Bitti 3 ohjaa LED 3:a
} // Funktion loppu


// Valoshow 1: kirjoittaa luvut 0, 1, 2 ... 15 binääriesityksenä neljällä ledillä
void show1(void) // Funktio ei ota parametreja eikä palauta mitään
{ // Funktion alku
    for (byte number = 0; number <= 15; number++) // Käydään läpi luvut 0-15
    { // Silmukan alku
        setLedPattern(number); // Näytetään luku binäärilukuna ledeillä (esim. 5 = 0101 = ledit 0 ja 2)
        delay(300); // Pieni viive (300 ms), jotta binääriesitys on helppo tunnistaa
    } // Silmukan loppu

    clearAllLeds(); // Sammutetaan lopuksi kaikki ledit
} // Funktion loppu


// Valoshow 2: ledit syttyvät yksi kerrallaan 0:sta 3:een ja toisto kiihtyy
void show2(void) // Funktio ei ota parametreja eikä palauta mitään
{ // Funktion alku
    unsigned int pause = 300; // Viive kuvioiden välillä millisekunteina, aluksi 300 ms

    while (pause >= 50) // Toistetaan, kunnes viive on pudonnut alle 50 ms:n
    { // Toiston alku
        for (byte i = 0; i < 4; i++) // Neljä vaihetta: ledi 0, ledit 0-1, ledit 0-2, ledit 0-3
        { // Silmukan alku
            setLedPattern((1 << (i + 1)) - 1); // i=0 -> 0001, i=1 -> 0011, i=2 -> 0111, i=3 -> 1111
            delay(pause); // Odotetaan hetki ennen seuraavaa vaihetta
        } // Silmukan loppu

        pause = pause * 3 / 4; // Nopeutetaan tahtia: seuraavan kierroksen viive on 75 % edellisestä
    } // Toiston loppu

    clearAllLeds(); // Sammutetaan lopuksi kaikki ledit
} // Funktion loppu
