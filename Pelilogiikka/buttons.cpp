#include "buttons.h" // Nappien funktion esittely ja tarvittavat Arduino- ja AVR-otsikkotiedostot



// buttonNumber on määritelty Pelilogiikka.ino koodissa
// 0 = A0
// 1 = A1
// 2 = A2
// 3 = A3
// 4 = A4 startti
extern volatile int buttonNumber; // extern = muuttuja on määritelty Pelilogiikka.ino-tiedostossa, volatile = keskeytys muuttaa sitä


// Tallennetaan painikkeiden edellinen tila luettavaksi
volatile byte previousButtonState; // volatile, koska keskeytyspalvelija päivittää arvoa


void initButtonsAndButtonInterrupts(void) // Alustaa napit, kutsutaan kerran setup-funktiossa
{ // Funktion alku
  /*
    Asetetaan A0-A4 input-pinneiksi.
    INPUT_PULLUP ottaa käyttöön Arduinon sisäisen pull-up-vastuksen.
    HIGH, painiketta ei paineta
    LOW, painiketta painetaan
  */
  for (byte pin = A0; pin <= A4; pin++) // Käydään läpi pinnit A0, A1, A2, A3 ja A4
  { // Silmukan alku
    pinMode(pin, INPUT_PULLUP); // Pinni sisääntuloksi sisäisellä pull-up-vastuksella
  } // Silmukan loppu

  /*
    Luetaan A0-A4-pinnien tämänhetkinen tila ja tallennetaan
    se previousButtonState-muuttujaan.
    PINC sisältää Arduino Unon analogipinnien A0-A5 tilat (portti C).
    Binaariluku 00011111 valitsee siitä vain bitit 0-4,
    A0 = bitti 0
    A1 = bitti 1
    A2 = bitti 2
    A3 = bitti 3
    A4 = bitti 4
  */
  previousButtonState = PINC & 0b00011111; // Maskilla (AND) otetaan talteen vain bitit 0-4

  //PCMSK1-rekisterillä valitaan, mitkä C-portin pinnit aiheuttavat Pin Change Interrupt -keskeytyksen (=tilanmuutoskeskeytys).

  // A0:n pinnin tilanmuutoskeskeytys päälle.
  PCMSK1 |= (1 << PCINT8); // Asetetaan bitti PCINT8 ykköseksi (pinni A0)

  // A1:n pinnin tilanmuutoskeskeytys päälle.
  PCMSK1 |= (1 << PCINT9); // Asetetaan bitti PCINT9 ykköseksi (pinni A1)

  // A2:n pinnin tilanmuutoskeskeytys päälle.
  PCMSK1 |= (1 << PCINT10); // Asetetaan bitti PCINT10 ykköseksi (pinni A2)

  // A3:n pinnin tilanmuutoskeskeytys päälle.
  PCMSK1 |= (1 << PCINT11); // Asetetaan bitti PCINT11 ykköseksi (pinni A3)

  // A4:n pinnin tilanmuutoskeskeytys päälle.
  PCMSK1 |= (1 << PCINT12); // Asetetaan bitti PCINT12 ykköseksi (pinni A4)

  //PCICR-rekisterillä otetaan käyttöön koko Pin Change Interrupt-ryhmä 1. PCIE1 tarkoittaa Pin Change Interrupt Enable 1.
  PCICR |= (1 << PCIE1); // Asetetaan PCIE1-bitti ykköseksi, jolloin ryhmän 1 (A0-A5) keskeytykset ovat käytössä

  //Sallitaan kaikki mikrokontrollerin keskeytykset. Tämän jälkeen Arduino voi suorittaa PCINT1_vect-keskeytyspalvelijan, kun A0-A4-pinnien tila muuttuu.
  sei(); // Sallitaan keskeytykset (set enable interrupts)
} // Funktion loppu


// Nappien pinnikeskeytys C-portille (A0-A4)
// Keskeytys vain tunnistaa, mitä nappia painettiin. Kohinanpoisto tehdään Pelilogiikka.ino:n loop-funktiossa.
ISR(PCINT1_vect) // Tämä ajetaan automaattisesti, kun jonkin napin pinni (A0-A4) muuttaa tilaansa
{ // Keskeytyspalvelin alkaa
  //Luetaan painikkeiden tämänhetkinen tila.
  //currentButtonState sisältää painikkeiden tämänhetkisen tilan.
  byte currentButtonState = PINC & 0b00011111; // Luetaan pinnit A0-A4 (bitit 0-4)

  //Selvitetään XOR-operaatiolla mikä pinni on muuttunut.
  byte changedPins = currentButtonState ^ previousButtonState; // XOR: bitti on 1 vain, jos se erosi edellisestä tilasta

  for (byte i = 0; i < 5; i++) // Käydään läpi kaikki viisi nappia (bitit 0-4)
  { // Silmukan alku
    // Jos pinni muuttui ja sen tila on nyt LOW (nappia painettu)
    if ((changedPins & (1 << i)) && !(currentButtonState & (1 << i))) // Tarkistetaan, onko tämä nappi juuri painettu alas
    { // Painallus käsitellään
      buttonNumber = i; // Tallennetaan painetun napin numero (0 = A0 ... 4 = A4 startti)
      break; // Reagoidaan vain yhteen nappiin kerrallaan
    } 
  } // Silmukan loppu

  //Lopuksi nykyinen painikkeiden tila tallennetaan vanhaksi tilaksi. Seuraavan keskeytyksen yhteydessä tätä arvoa verrataan uuteen PINC-arvoon XOR-operaatiolla.
  previousButtonState = currentButtonState; // Tallennetaan nykyinen tila seuraavaa vertailua varten
} // Keskeytyspalvelu loppuu


#if BUTTONS_TESTI // Testiohjelma käännetään mukaan vain testitilassa
// ---------- Buttons-moduulin testiohjelma ----------
#define KOHINANPOISTO 1 // 1 = kohinanpoisto käytössä, 0 = pois (silloin yksi painallus voi tulostua useita kertoja)

static unsigned long testLastButtonTime = 0;        // Edellisen hyväksytyn painalluksen aikaleima (millis)
static const unsigned long testDebounceDelay = 110; // Estetään uudet reaktiot 110 ms ajan (sama arvo kuin pelissä)
static byte testedButtons = 0;                      // Muistetaan, mitä nappeja on painettu (bitti 0 = A0 ... bitti 4 = A4)
static bool allButtonsReported = false;             // Kerrotaan "kaikki napit testattu" vain kerran

void testButtonsSetup(void) // Testin alustus, kutsutaan kerran setup-funktiosta
{ // Funktion alku
  Serial.begin(115200); // Käynnistetään sarjayhteys (sarjamonitori 115200 baud)
  initButtonsAndButtonInterrupts(); // Alustetaan napit ja niiden keskeytykset (tämän tiedoston oma alustus)

  Serial.println(F("Buttons-testi alkaa.")); // Kerrotaan testin alkamisesta
  Serial.println(F("Paina nappeja A0-A4 (pinnit 14-18).")); // Ohje testaajalle
  if (KOHINANPOISTO) // Jos kohinanpoisto on käytössä
  { // Kohinanpoiston tilan ilmoitus
    Serial.println(F("Kohinanpoisto: KAYTOSSA (yksi painallus = yksi tulostus).")); // Kerrotaan tila
  } 
  else // Muuten kohinanpoisto on pois
  { // Kohinanpoiston tilan ilmoitus
    Serial.println(F("Kohinanpoisto: POIS (kytkinvarahtely voi tulostaa useita kertoja).")); // Kerrotaan tila
  } 
} // Funktion loppu


void testButtonsLoop(void) // Testin toistuva osa, kutsutaan loop-funktiosta
{ // Funktion alku
  if (buttonNumber >= 0) // Jos keskeytys on tallentanut napin painalluksen (arvo ei ole enää -1)
  { // Napin käsittelyn aloitus
    noInterrupts(); // Estetään keskeytykset hetkeksi, jottei keskeytys muuta arvoa kesken lukemisen (int on 2 tavua)
    int btn = buttonNumber; // Otetaan painetun napin numero talteen omaan muuttujaan
    buttonNumber = -1; // Nollataan lippu heti
    interrupts(); // Sallitaan keskeytykset taas

    // Hyväksytään painallus, jos kohinanpoisto on pois tai edellisestä hyväksytystä painalluksesta on kulunut yli 110 ms
    if (!KOHINANPOISTO || millis() - testLastButtonTime > testDebounceDelay) // Kohinanpoisto
    { // Hyväksytyn painalluksen käsittely
      testLastButtonTime = millis(); // Päivitetään aikaleima

      Serial.print(F("Nappia ")); // Tulostetaan teksti "Nappia "
      Serial.print(A0 + btn); // Tulostetaan pinnin numero (A0 = 14, A1 = 15, A2 = 16, A3 = 17, A4 = 18)
      Serial.println(F(" painettu")); // Tulostetaan teksti " painettu" ja rivinvaihto

      testedButtons |= (1 << btn); // Merkitään tämä nappi testatuksi

      if (testedButtons == 0b00011111 && !allButtonsReported) // Jos kaikki viisi nappia on painettu ja ilmoitusta ei ole vielä tehty
      { // Ilmoitus testin onnistumisesta
        allButtonsReported = true; // Muistetaan, että ilmoitus on tehty
        Serial.println(F("Kaikki 5 nappia aiheuttivat keskeytyksen: TESTI OK")); // Todiste kaikkien nappien toiminnasta
      } // 
    } // 
  } // 
} // Funktion loppu
#endif 
