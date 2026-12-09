#include <Arduino.h> // Arduinon perusmäärittelyt ja rekisterien nimet (PORTB, DDRB, PB0 jne.)
#include "display.h" // Näyttöfunktioiden esittelyt (initDisplay, showNumber)
 
// Näyttö on kytketty kahteen ketjutettuun 74HC595-shiftrekisteriin,
// jotka jaetaan samalla 3-johtoisella väylällä (DS, SRCLK, RCLK).
// Kaikki pinnit ovat Arduino Unolla PORTB:ssä (digitaalipinnit 8-13 = PB0-PB5),
// joten ohjaus tehdään suoraan rekistereillä.
//
// DS    (data, SER)               = pinni 8  = PB0
// RCLK  (latch, ST_CP)            = pinni 10 = PB2
// SRCLK (kello, SH_CP)            = pinni 11 = PB3
// SRCLR (nollaus, aktiivinen 0)   = pinni 12 = PB4
// (pinni 9 ei ole käytössä näytön ohjaukseen)
 
#define DS_BIT     PB0 // Datalinjan bitti PORTB-rekisterissä (pinni 8)
#define RCLK_BIT   PB2 // Latch-linjan bitti PORTB-rekisterissä (pinni 10)
#define SRCLK_BIT  PB3 // Kellolinjan bitti PORTB-rekisterissä (pinni 11)
#define SRCLR_BIT  PB4 // Nollauslinjan bitti PORTB-rekisterissä (pinni 12)
 
// 7-segmenttitaulukko numeroille 0-9.
// Bittijärjestys: DP G F E D C B A (1 = segmentti palaa)

static const byte digitPatterns[10] = // Taulukko, jossa on kunkin numeron segmenttikuvio (static = näkyy vain tässä tiedostossa)
{ // Taulukon alku
  0b00111111, // 0
  0b00000110, // 1
  0b01011011, // 2
  0b01001111, // 3
  0b01100110, // 4
  0b01101101, // 5
  0b01111101, // 6
  0b00000111, // 7
  0b01111111, // 8
  0b01101111  // 9
}; // Taulukon loppu
 
// Siirtää yhden tavun shiftrekisteriin, MSB (bitti 7) ensin.
// Vastaa Arduinon shiftOut()-funktiota, mutta tehty suoraan PORTB-rekisterillä.
static void shiftOutByte(byte data) // data on siirrettävä tavu (8 bittiä)
{ // Funktion alku
  for (int i = 7; i >= 0; i--) // Käydään bitit läpi bitistä 7 (MSB) bittiin 0
  { // Silmukan alku
    // Asetetaan data-linja seuraavan bitin mukaan
    if (data & (1 << i)) // Jos tämän bitin arvo on 1
    { // Ehdon alku
      PORTB |= (1 << DS_BIT); // Asetetaan datalinja korkeaksi (1)
    } // Ehdon loppu
    else // Muuten bitin arvo on 0
    { // Muuten-haaran alku
      PORTB &= ~(1 << DS_BIT); // Asetetaan datalinja matalaksi (0)
    } // Muuten-haaran loppu
 
    // Kellopulssi: nousureunalla shiftrekisteri lukee DS-linjan tilan
    PORTB |= (1 << SRCLK_BIT); // Kello ylös: rekisteri lukee datalinjan bitin
    PORTB &= ~(1 << SRCLK_BIT); // Kello alas: valmistaudutaan seuraavaan bittiin
  } // Silmukan loppu
} // Funktion loppu
 
// Siirtää shiftrekisterien sisällön näkyviin ulostuloon (latch)
static void latchOutput() // Funktio ei ota parametreja eikä palauta mitään
{ // Funktion alku
  PORTB |= (1 << RCLK_BIT); // Latch ylös: siirretään rekisterien sisältö näytölle
  PORTB &= ~(1 << RCLK_BIT); // Latch alas: palautetaan latch-linja lepotilaan
} // Funktion loppu
 
void initDisplay() // Alustaa näytön, kutsutaan kerran setup-funktiossa
{ // Funktion alku
  // Asetetaan ohjauspinnit lähdöiksi
  DDRB |= (1 << DS_BIT) | (1 << RCLK_BIT) | (1 << SRCLK_BIT) | (1 << SRCLR_BIT); // DDRB-rekisterin bitti 1 = pinni on lähtö
 
  // SRCLR on aktiivinen matalalla -> pidetään ykkösenä, jotta rekisteri
  // toimii normaalisti (ei jatkuvaa nollausta)
  PORTB |= (1 << SRCLR_BIT); // Nollauslinja korkeaksi
 
  // Kello ja latch alas alkutilassa
  PORTB &= ~(1 << SRCLK_BIT); // Kellolinja matalaksi
  PORTB &= ~(1 << RCLK_BIT); // Latch-linja matalaksi
 
  showNumber(0); // Näytetään aluksi luku 0
} // Funktion loppu
 
void showNumber(int number) // number on näytettävä luku
{ // Funktion alku
  if (number < 0) // Jos luku on alle nollan
  { // Ehdon alku
    number = 0; // Rajataan luku nollaan
  } // Ehdon loppu
  if (number > 99) // Jos luku on yli 99
  { // Ehdon alku
    number = 99; // kaksinumeroinen näyttö, rajataan 0-99
  } // Ehdon loppu
 
  int tens = number / 10; // Kymmenet: esim. 47 / 10 = 4 (kokonaisluvun jakolasku pudottaa desimaalit)
  int units = number % 10; // Ykköset: esim. 47 % 10 = 7 (jakojäännös)
 
  // Siirretään molemmat numerot ketjutettuihin rekistereihin.
  // Kuviot käännetään ~-operaattorilla (0 <-> 1), koska näyttö ohjataan käänteisesti (0 = segmentti palaa)
  shiftOutByte(~digitPatterns[tens]); // Ensin kymmenet (siirtyvät ketjun toiseen rekisteriin)
  shiftOutByte(~digitPatterns[units]); // Sitten ykköset (jäävät ensimmäiseen rekisteriin)
 
  latchOutput(); // Näytetään siirretyt numerot näytöllä
} // Funktion loppu