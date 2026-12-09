#ifndef BUTTONS_H // Estetään saman header-tiedoston sisällyttäminen useaan kertaan (include guard)
#define BUTTONS_H // Merkitään header-tiedosto sisällytetyksi

#include <Arduino.h> // Arduinon perusfunktiot (pinMode, millis jne.)
#include <avr/io.h> // Mikrokontrollerin rekisterien nimet (PINC, PCMSK1 jne.)
#include <avr/interrupt.h> // Keskeytysten käyttö (ISR, cli, sei)

// Buttons-moduulin testitila: 0 = ei testiä (normaali peli), 1 = ajetaan nappien testi
#ifndef BUTTONS_TESTI // Jos testitilaa ei ole määritelty muualla
#define BUTTONS_TESTI 0 // Oletuksena testi on pois päältä. Vaihdetaan arvoon 1, kun haluaa testata napit. Palautetaan 0 ennen pelin pelaamista!
#endif // Testitilan oletusarvon loppu


/*
initButtonsAndButtonInterrupts()

  Alustaa Speden Spelit -pelin kaikki viisi painiketta.

  A0 = pelin painike 0
  A1 = pelin painike 1
  A2 = pelin painike 2
  A3 = pelin painike 3
  A4 = pelin käynnistyspainike 4

  Funktio:
  1. Asettaa painikkeiden pinnit input-tilaan.
  2. Ottaa käyttöön Arduinon sisäiset pull-up-vastukset.
  3. Ottaa Pin Change Interrupt -keskeytykset käyttöön A0-A4-pinneille.

  Painalluksen jälkeen keskeytyspalvelija ISR(PCINT1_vect) (buttons.cpp)
  tallentaa napin numeron (0-4) Pelilogiikka.ino:ssa määriteltyyn
  buttonNumber-muuttujaan. Kohinanpoisto (kytkinvärähtely) tehdään
  Pelilogiikka.ino:n loop-funktiossa.
*/
void initButtonsAndButtonInterrupts(void); // Funktion esittely: kutsutaan kerran setup-funktiossa

#if BUTTONS_TESTI // Testifunktiot ovat mukana vain testitilassa
/*
testButtonsSetup() ja testButtonsLoop()

  Buttons-moduulin testiohjelma. Testi todistaa, että:
  1. kaikki napit (A0-A4) aiheuttavat keskeytyksen
  2. jokaisen painalluksen jälkeen sarjamonitorille (115200 baud) tulostuu
     "Nappia X painettu", missä X on Arduinon pinnin numero (A0 = 14 ... A4 = 18)
  3. kohinanpoisto toimii eli yksi painallus tulostuu vain kerran
*/
void testButtonsSetup(void); // Testin alustus: kutsutaan pääohjelman setup-funktiosta
void testButtonsLoop(void); // Testin toistuva osa: kutsutaan pääohjelman loop-funktiosta
#endif // Testifunktioiden esittelyjen loppu

#endif 
