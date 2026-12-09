
//Estetään saman header-tiedoston sisällyttäminen useean kertaan ("include guard")
#ifndef LEDS_H
#define LEDS_H

// Alustaa LEDit käyttöä varten = määritellään pinnit OUTPUT-tilaan
void initLeds(void);

// Sytyttää halutun LEDin.
// ledNumber voi olla 0, 1, 2 tai 3.
void setLed(int ledNumber);

// Sammuttaa kaikki LEDit
void clearAllLeds(void);

// Sytyttää kaikki LEDit
void setAllLeds(void);

// Valoshow 1: näyttää luvut 0-15 binäärilukuna neljällä ledillä (ledi 0 = pienin bitti).
// Jokaisen luvun jälkeen on pieni viive, jotta luku on helppo tunnistaa. Kutsutaan ennen peliä tai pelin jälkeen.
void show1(void);

// Valoshow 2: ensin palaa ledi 0, sitten ledit 0 ja 1, sitten ledit 0-2 ja lopuksi kaikki ledit.
// Show toistuu kiihtyvällä tahdilla. Kutsutaan ennen peliä tai pelin jälkeen.
void show2(void);

#endif