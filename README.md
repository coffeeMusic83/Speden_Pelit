# Speden Spelit – Arduino-reaktiopeli

> **EN:** A reaction game for Arduino Uno (OAMK group project). A random LED lights up and the player has to press the matching button. The game speeds up as the score grows. Written in C/C++ with timer and pin change interrupts, a 74HC595-driven two-digit display and a modular code structure.

Arduino Uno -pohjainen reaktiopeli, joka toteutettiin Oulun ammattikorkeakoulun (OAMK) ryhmätyönä. Peli sytyttää satunnaisen ledin, ja pelaajan pitää painaa sitä vastaavaa nappia mahdollisimman nopeasti. Jokaisesta oikeasta painalluksesta saa pisteen, ja peli nopeutuu pisteiden kasvaessa.

📹 **Esittelyvideo:** [Speden Spelit YouTubessa](https://www.youtube.com/watch?v=JH7E96O2V20)

---

## Pelin säännöt

1. Käynnistä peli start-napilla (A4).
2. Yksi neljästä ledistä syttyy satunnaisesti. Paina samaa numeroa vastaavaa nappia (A0–A3 vastaavat ledejä 0–3). Jokaisella ledillä on oma äänensä.
3. Oikea painallus antaa pisteen (näkyy kaksinumeroisella näytöllä) ja ledi sammuu.
4. Joka 10. pisteellä ledit alkavat syttyä 10 % nopeammin. Alussa ledi syttyy kerran sekunnissa ja 90 pisteen kohdalla noin 0,4 sekunnin välein.
5. Peli päättyy, kun
   - painat väärää nappia,
   - jäät 10 ledin verran jälkeen (ledejä on syttynyt 10 enemmän kuin ehdit painaa), tai
   - saavutat 99 pistettä (näytön maksimi).
6. Pelin päätyttyä ledit näyttävät valoshow'n, pisteet jäävät näytölle ja uusi peli alkaa start-napilla.

Käynnistyksessä näytössä on luku 88 ja ledit esittävät valoshow'n.

---

## Laitteisto

- Arduino Uno (ATmega328P)
- 4 lediä
- 5 painonappia (4 pelinappia ja start-nappi)
- Piezo-summeri
- Kaksinumeroinen 7-segmenttinäyttö, jota ohjataan kahdella ketjutetulla 74HC595-siirtorekisterillä
- Vastukset, kytkentälevy ja johdot

### Pinnit

| Komponentti | Pinni |
|---|---|
| Ledit 0–3 | 7, 5, 4, 3 |
| Pelinapit 0–3 | A0, A1, A2, A3 |
| Start-nappi | A4 |
| Summeri | A5 |
| Näyttö: DS (data) | 8 |
| Näyttö: RCLK (latch) | 10 |
| Näyttö: SRCLK (kello) | 11 |
| Näyttö: SRCLR (nollaus) | 12 |

Napit kytketään pinnin ja maan (GND) väliin, ja Arduinon sisäiset pull-up-vastukset ovat käytössä, joten painettu nappi lukee LOW. Näytön segmenttejä ohjataan käänteisesti (0 sytyttää segmentin).

---

## Ohjelmisto

Koodi on jaettu moduuleihin, jotta pelilogiikan ei tarvitse tietää laitteen pinneistä.

| Tiedosto | Tehtävä |
|---|---|
| `Pelilogiikka.ino` | `setup()` ja `loop()`, pelin kulku, pisteet, ajastimen alustus ja ajastinkeskeytys |
| `buttons.cpp` / `buttons.h` | Nappien alustus ja nappikeskeytys (`ISR(PCINT1_vect)`), nappitesti |
| `leds.cpp` / `leds.h` | `setLed()`, `clearAllLeds()`, `setAllLeds()` sekä valoshow't `show1()` ja `show2()` |
| `display.cpp` / `display.h` | Kaksinumeroisen näytön ohjaus (`showNumber()`), siirtorekisterin ohjaus suoraan `PORTB`-rekisterillä |

### Tekniset ratkaisut

- **Ajastin:** Timer1 CTC-tilassa, esijakaja 1024 ja `OCR1A = 15624`, jolloin ledi syttyy 1 Hz:n tahtiin. Nopeutus pienentää `OCR1A`-arvoa 10 %.
- **Keskeytykset ovat lyhyitä:** ajastinkeskeytys vain arpoo ledin ja nostaa lipun, ja nappikeskeytys vain tallentaa painetun napin numeron. Varsinainen peli pyörii `loop()`-funktiossa. Keskeytysten ja pääohjelman yhteiset muuttujat on merkitty `volatile`.
- **Nappien kohinanpoisto:** kytkinvärähtely poistetaan ohjelmallisesti, ja painallus hyväksytään vain, jos edellisestä on yli 110 ms.
- **Ledijono:** arvotut ledit tallennetaan listaan, jotta pelaaja voi olla jäljessä ja ledit tarkistetaan oikeassa järjestyksessä.
- **Satunnaisuus:** satunnaislukujen alkuarvo luetaan kelluvasta analogipinnistä (A0) käynnistyksessä ja `micros()`-arvosta jokaisen pelin alussa.
- **Ledikohtaiset äänet:** taulukko `freq[]` sisältää jokaisen ledin taajuuden (D-duurisointu), ja pelin loppuun on oma matala ääni.

---

## Käyttöönotto

1. Asenna [Arduino IDE](https://www.arduino.cc/en/software).
2. Avaa `Pelilogiikka/Pelilogiikka.ino` (Arduino IDE vaatii, että kansio ja .ino-tiedosto ovat samannimiset), valitse kortiksi **Arduino Uno** ja lataa ohjelma laitteelle.

Ulkopuolisia kirjastoja ei tarvita, vain Arduinon oma ydin.

### Nappien testi

Nappimoduulille on oma testitila. Vaihda `buttons.h`:ssa `BUTTONS_TESTI` arvoon `1`, lataa ohjelma ja avaa sarjamonitori (115200 baud). Jokaisesta painalluksesta tulostuu `Nappia X painettu`, missä X on pinnin numero (A0 = 14 … A4 = 18). Kun kaikkia viittä nappia on painettu, tulostuu `TESTI OK`. Palauta arvoksi `0`, kun haluat pelata.

---

## Mitä opin

- Ajastimen ja pinnin tilanmuutoskeskeytysten käyttö rekisteritasolla
- Kytkinvärähtelyn (debounce) poisto ohjelmallisesti
- Moduulirakenne ja useamman tekijän koodien yhdistäminen yhdeksi ohjelmaksi
- Siirtorekisterin ja 7-segmenttinäytön ohjaus bittioperaatioilla
- Laitteen kokoaminen kytkentälevylle ja testaaminen

## Jatkokehitys

- Parhaiden tulosten tallennus (EEPROM)
- Vaikeustasot
- Valoshow'n toteutus ilman `delay()`-funktiota, jotta start-nappi toimii heti pelin jälkeen

---

## Tekijät

Neljän hengen ryhmätyö, OAMK. Jokainen ryhmän jäsen toteutti yhden moduulin.

**Oma osuuteni:** pelilogiikka (`Pelilogiikka.ino`), kaikkien moduulien yhdistäminen toimivaksi kokonaisuudeksi sekä pelin rakentaminen ja testaaminen kytkentälevyllä.

## Tekoälyn käyttö

Tekoälyavustinta on käytetty apuna koodin kommentoinnissa, testiohjelman ja valoshow'n kirjoittamisessa sekä dokumentaation laatimisessa.
