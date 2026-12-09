#include "display.h"   // Näytön ohjaukseen tarkoitettu tiedosto
#include "buttons.h"   // Nappien käsittelyyn tarkoitettu tiedosto
#include "leds.h"      // Ledien ohjaukseen tarkoitettu tiedosto

#define BUZZER_PIN A5 // Summeri kytketty A5-pinniin

#define MAX_SCORE 99 // Pelin suurin pistemäärä (kaksinumeroinen näyttö näyttää enintään 99)
#define LIST_SIZE (MAX_SCORE + 11) // Listojen koko: pisteraja + enintään 10 ledin ennakko + 1 varmuuden vuoksi

volatile int buttonNumber = -1;           // Nappipainalluksen indeksi (-1 = ei painallusta)
volatile bool newTimerInterrupt = false;  // Ajastinkeskeytyksen lippu
volatile int nextRandomLed = -1;          // ISR:n arpoma seuraava ledi


// Pelin sisäinen tila
static int randomNumbers[LIST_SIZE];      // Arvotut ledit
static int userPushes[LIST_SIZE];         // Käyttäjän painamat napit
static int randomNumberCount = 0;         // Generoitujen lukujen määrä
static int userPushCount = 0;             // Käyttäjän painallusten määrä
static bool gameRunning = false;          // Pelin tila (käynnissä / ei)

// Kohinanpoisto (kytkinvärähtely) tehdään tässä pääohjelmassa
static unsigned long lastButtonTime = 0;             // Edellisen hyväksytyn painalluksen aikaleima (millis)
static const unsigned long debounceDelay = 110;      // Estetään uudet reaktiot 110 ms ajan

uint16_t freq[] = { 1175, 1478, 1760, 2349, 587 }; // Äänet hertseinä: indeksit 0-3 = ledien 0-3 omat äänet, indeksi 4 = pelin loppuääni

void setup() // Setup ajetaan kerran, kun Arduino käynnistyy
{ // Setup-funktion alku
#if BUTTONS_TESTI // Buttons-moduulin testitila (BUTTONS_TESTI määritelty buttons.h:ssa)
  testButtonsSetup(); // Alustetaan napit ja sarjayhteys testiä varten (toiminto on tiedostossa buttons.cpp)
  return; // Poistutaan setupista, peliä ei käynnistetä testitilassa
#endif // Testitilan setupin loppu
  pinMode(BUZZER_PIN, OUTPUT); // Asetetaan summerin pinni lähdöksi, jotta sillä voi soittaa ääniä

  // Varmistaa, että peli arpoo ledit joka käynnistyksellä eri järjestyksessä
  randomSeed(analogRead(A0)); // Luetaan tyhjän pinnin satunnainen jännite ennen kuin A0 asetetaan pull-up-tilaan (muuten arvo olisi aina sama)

  // Alustetaan moduulit
  initLeds(); // Valmistellaan ledit käyttöä varten
  initDisplay(); // Valmistellaan näyttö käyttöä varten
  initializeTimer(); // Käynnistetään ajastin, joka antaa pelille tahdin
  initButtonsAndButtonInterrupts(); // Alustetaan napit ja niiden keskeytykset (A0-A4), toiminto on tiedostossa buttons.cpp

  showNumber(88); // Näytetään näytöllä luku 88 (aloitusnäyttö)
  show2(); // Valoshow 2 ennen peliä (leds.cpp): ledit syttyvät kiihtyvällä tahdilla, kestää noin 4 sekuntia
  initializeGame(); // Nollataan pelin muuttujat alkutilaan (tyhjentää myös show:n aikana tulleet painallukset)
} // Setup-funktion loppu

void loop() // Loop toistuu uudestaan koko ajan
{ // Loop-funktion alku
#if BUTTONS_TESTI // Buttons-moduulin testitila
  testButtonsLoop(); // Käsitellään napin painallukset ja tulostetaan ne sarjamonitorille (buttons.cpp)
  return; // Poistutaan loopista, peliä ei pelata testitilassa
#endif // Testitilan loopin loppu
  // Käsitellään napin painaminen
  if (buttonNumber >= 0) // Jos jotain nappia on painettu (arvo ei ole enää -1)
  { 
    noInterrupts(); // Estetään keskeytykset hetkeksi, jottei keskeytys muuta arvoa kesken lukemisen (int on 2 tavua)
    int btn = buttonNumber; // Otetaan painetun napin numero talteen omaan muuttujaan
    buttonNumber = -1; // Nollataan lippu heti
    interrupts(); // Sallitaan keskeytykset taas

    // Kohinanpoisto: hyväksytään painallus vain, jos edellisestä hyväksytystä painalluksesta on kulunut yli 110 ms
    if (millis() - lastButtonTime > debounceDelay) // Jos edellisestä painalluksesta on kulunut tarpeeksi aikaa
    { // Hyväksytty painallus käsitellään
      lastButtonTime = millis(); // Päivitetään aikaleima

      if (!gameRunning) // Jos peli ei ole käynnissä
      { // Pelin ollessa pysähtynyt, nappi 4 (A4/start) käynnistää pelin 
        
        if (btn == 4) // Jos painettu nappi on start-nappi
        { // Pelin käynnistys
          startTheGame(); // Aloitetaan uusi peli
        } 
      } // Pelin ollessa pysähtynyt 
      else // Muuten peli on käynnissä
      { // Pelin ollessa käynnissä 
        // Pelin aikana tarkistetaan napit 0-3 (A0-A3)
        if (btn >= 0 && btn <= 3) // Jos painettu nappi on yksi neljästä pelinapista
        { // Pelinapin käsittely aloitetaan
          checkGame(btn); // Tarkistetaan, oliko painallus oikein
        } 
      } 
    }  
  } // Napin käsittely lopetetaan

  // Ajastinkeskeytyksen käsittely
  if (newTimerInterrupt == true) // Jos ajastin on antanut uuden merkin
  { 
    newTimerInterrupt = false; // Nollataan lippu

    if (gameRunning) // Jos peli on käynnissä
    { 
      // Tarkistetaan, onko pelaaja jäänyt jälkeen yli 10 painallusta
      if (randomNumberCount - userPushCount >= 10) // Jos ledejä on tullut 10 tai enemmän kuin pelaaja on painanut
      {
        gameOver(); // Päättää pelin
      } 
      else // Muuten pelaaja on vielä tahdissa mukana
      { // Uuden ledin sytytys
        int nextLed = nextRandomLed; // Otetaan keskeytyksen arpoma ledi talteen
        randomNumbers[randomNumberCount] = nextLed; // Tallennetaan ledi listaan, jotta sitä voi verrata pelaajan painallukseen
        randomNumberCount++; // Kasvatetaan arvottujen ledien laskuria yhdellä

        setLed(nextLed); // Sytyttää arvotun ledin
        tone(BUZZER_PIN, freq[nextLed], 100); // Soittaa jokaiselle ledille oman äänen
      } 
    } 
  } 
} // Loop-funktion loppu

// Timer1 alustus CTC-tilaan (Clear Timer on Compare Match). Ajastimen laskuri nollautuu automaattisesti aina, kun sen arvo 
//saavuttaa tietyn vertailuarvon.
void initializeTimer(void) // Funktio, joka asettaa ajastimen toimintaan
{ // Ajastimen alustus
  cli(); // Estetään keskeytykset hetkeksi, jotta asetukset eivät mene sekaisin
  TCCR1A = 0; // Nollataan ajastimen ensimmäinen asetusrekisteri
  TCCR1B = 0; // Nollataan ajastimen toinen asetusrekisteri
  TCNT1  = 0; // Nollataan ajastimen laskuri

  OCR1A = 15624; // 1 Hz aloitustaajuus

  TCCR1B |= (1 << WGM12);              // CTC-tila
  TCCR1B |= (1 << CS12) | (1 << CS10); // Prescaler (esijakaja) 1024 (= 2^10). Mikrokontrollerin kello-
                                        //taajuus on jaettu kymmenen binäärivaiheen läpi (16MHz / 1024 = 15625 Hz).
  TIMSK1 |= (1 << OCIE1A);             // Vertailukeskeytys päälle
  sei();                               // Sallitaan keskeytykset taas
}                                     

// Timer1-keskeytyspalvelija
ISR(TIMER1_COMPA_vect) // Tämä ajetaan automaattisesti aina, kun ajastin saavuttaa asetetun arvon
{ // Ajastinkeskeytyksen alku
  if (gameRunning) // Toimitaan vain, jos peli on käynnissä
  { 
    nextRandomLed = random(0, 4); // Arpoo ledin suoraan keskeytyksessä
    newTimerInterrupt = true;     // Kerrotaan loop-funktiolle, että uusi ledi on arvottu
  } 
} 

// Nappien alustus (initButtonsAndButtonInterrupts) ja nappikeskeytys ISR(PCINT1_vect) ovat tiedostossa buttons.cpp.
// Keskeytys tallentaa painetun napin numeron muuttujaan buttonNumber, jonka loop-funktio lukee ja jonka kohinanpoisto tehdään loop-funktiossa.

// Tarkistetaan pelaajan painallus
void checkGame(byte nbrOfButtonPush) // Funktio saa parametrina painetun napin numeron
{ 
  if (userPushCount >= randomNumberCount) // Jos pelaaja on jo vastannut kaikkiin sytytettyihin ledeihin (uusi ledia ei ole vielä syttynyt)
  { // Ylimääräisen painalluksen käsittely
    return; // Ohitetaan painallus, jotta sitä ei verrata vanhaan arvoon listassa
  }   

  userPushes[userPushCount] = nbrOfButtonPush; // Tallennetaan pelaajan painallus listaan

  if (userPushes[userPushCount] == randomNumbers[userPushCount]) // Jos painettu nappi on sama kuin sytytetty ledi
  { // Oikea painallus
    userPushCount++; // Kasvatetaan oikeiden painallusten määrää yhdellä
    showNumber(userPushCount); // Päivitetään pisteet näytölle
    clearAllLeds();            // Sammutetaan ledi onnistuneen painalluksen jälkeen

    if (userPushCount >= MAX_SCORE) // Jos pisteraja (99) on täynnä
    { // Täydet pisteet
      gameOver(); // Peli päättyy, koska näyttö ei näytä isompaa lukua 
      return; // Poistutaan, jotta nopeutusta ei enää tehdä
    } 

    if (userPushCount % 10 == 0) // Jos pisteet ovat täysi kymmenen (10, 20, 30...)
    { // Nopeutus aloitetaan
      if (OCR1A > 3000) // Nopeutetaan vain, jos peli ei ole vielä liian nopea
      // Alaraja nopeudelle (n. 0.19s viive). Asetetaan alaraja nopeudelle, jotta valot eivät syttyisi liian nopeasti.
       //Aika on n.0.19s (190ms) eli tuon verran viivettä valojen välillä. 
       //OCR1A-arvo / taajuus = 3000 / 15625 Hz = 0.192 s (noin)
      { // Vähentäminen aloitetaan
        OCR1A = OCR1A * 0.9; // Pienennetään viivettä 10 % (100% - 10% = 90% = 0.9)
        if (TCNT1 >= OCR1A) // Jos laskuri on jo uuden (pienemmän) vertailuarvon ohi, se laskisi 65535:een asti (jopa 4 s tauko)
        { // Laskurin korjaus
          TCNT1 = OCR1A - 2; // Siirretään laskuri aivan vertailuarvon viereen, jolloin ledi syttyy heti eikä tule turhaa taukoa
        } 
      } 
    } 
  } 
  else // Muuten painallus oli väärä
  { 
    gameOver(); // Väärä nappi -> Peli päättyy
  } 
} 

// Alustaa pelin muuttujat alkutilaan
void initializeGame(void) // Funktio, joka nollaa pelin
{ 
  randomNumberCount = 0; // Nollataan arvottujen ledien määrä
  userPushCount = 0; // Nollataan pelaajan painallukset
  gameRunning = false; // Peli ei ole vielä käynnissä
  buttonNumber = -1; // Tyhjennetään mahdollinen vanha napinpainallus
  newTimerInterrupt = false; // Tyhjennetään mahdollinen vanha ajastinmerkki

  clearAllLeds(); // Sammutetaan kaikki ledit
  showNumber(0); // Näytetään alussa 0
} 

// Käynnistää uuden pelikierroksen
void startTheGame(void) // Funktio, joka aloittaa uuden pelin
{ 
  initializeGame(); // Nollataan ensin kaikki alkutilaan
  randomSeed(micros()); // Jokainen peli alkaa eri satunnaissarjalla (start-napin painallusajankohta on satunnainen)
  OCR1A = 15624; // Palautetaan aloitustaajuus
  TCNT1 = 0; // Nollataan ajastimen laskuri, jotta ensimmäinen ledi syttyy aina täsmälleen yhden sekunnin kuluttua startista
  gameRunning = true; // Merkitään peli käynnissä olevaksi (asetetaan vasta lopuksi, jotta ajastin ei ehdi arpoa ledia kesken alustuksen)
} 

// Päättää pelin virheeseen, viiveeseen tai täyteen pistemäärään
void gameOver(void) // Funktio, joka lopettaa pelin
{ 
  gameRunning = false; // Merkitään peli päättyneeksi

  tone(BUZZER_PIN, freq[4], 1000); // Soittaa pitkän, matalan äänen (587 Hz, 1000 ms) kun peli loppuu

  showNumber(userPushCount); // Jätetään lopulliset pisteet näytölle
  show1(); // Valoshow 1 pelin jälkeen (leds.cpp): ledit näyttävät luvut 0-15 binäärilukuina, kestää noin 5 sekuntia
  setAllLeds(); // Sytytetään lopuksi kaikki ledit pelin päättymisen merkiksi
  buttonNumber = -1; // Tyhjennetään show:n aikana tulleet painallukset, jottei uusi peli käynnisty vahingossa
} // Pelin lopetus