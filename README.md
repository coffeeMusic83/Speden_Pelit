# Speden Spelit – Arduino reaction game

A reaction game for Arduino Uno, built as a group project at Oulu University of Applied Sciences (OAMK). The game lights up a random LED, and the player has to press the matching button as quickly as possible. Every correct press scores a point, and the game speeds up as the score grows.

📹 **Demo video:** [Speden Spelit on YouTube](https://www.youtube.com/watch?v=JH7E96O2V20)

---

## Rules of the game

1. Start the game with the start button (A4).
2. One of the four LEDs lights up at random. Press the button with the same number (A0–A3 correspond to LEDs 0–3). Each LED has its own sound.
3. A correct press scores a point (shown on the two-digit display) and the LED turns off.
4. Every 10 points, the LEDs start lighting up 10% faster. At the start an LED lights up once per second, and at 90 points roughly every 0.4 seconds.
5. The game ends when
   - you press the wrong button,
   - you fall 10 LEDs behind (10 more LEDs have lit up than you have pressed), or
   - you reach 99 points (the display maximum).
6. When the game ends, the LEDs play a light show, the score stays on the display and a new game starts with the start button.

At power-up the display shows 88 and the LEDs play a light show.

---

## Hardware

- Arduino Uno (ATmega328P)
- 4 LEDs
- 5 push buttons (4 game buttons and a start button)
- Piezo buzzer
- Two-digit 7-segment display driven by two daisy-chained 74HC595 shift registers
- Resistors, breadboard and wires

### Pins

| Component | Pin |
|---|---|
| LEDs 0–3 | 7, 5, 4, 3 |
| Game buttons 0–3 | A0, A1, A2, A3 |
| Start button | A4 |
| Buzzer | A5 |
| Display: DS (data) | 8 |
| Display: RCLK (latch) | 10 |
| Display: SRCLK (clock) | 11 |
| Display: SRCLR (clear) | 12 |

The buttons are wired between the pin and ground (GND), and the Arduino's internal pull-up resistors are enabled, so a pressed button reads LOW. The display segments are active-low (0 turns a segment on).

---

## Software

The code is split into modules so that the game logic does not need to know about the hardware pins.

| File | Purpose |
|---|---|
| `Pelilogiikka.ino` | `setup()` and `loop()`, game flow, scoring, timer setup and the timer interrupt |
| `buttons.cpp` / `buttons.h` | Button setup and the button interrupt (`ISR(PCINT1_vect)`), button test |
| `leds.cpp` / `leds.h` | `setLed()`, `clearAllLeds()`, `setAllLeds()` and the light shows `show1()` and `show2()` |
| `display.cpp` / `display.h` | Two-digit display control (`showNumber()`), shift register control directly through the `PORTB` register |

### Technical solutions

- **Timer:** Timer1 in CTC mode, prescaler 1024 and `OCR1A = 15624`, so an LED lights up at 1 Hz. Speeding up reduces the `OCR1A` value by 10%.
- **Interrupts are kept short:** the timer interrupt only picks a random LED and sets a flag, and the button interrupt only stores the number of the pressed button. The actual game runs in `loop()`. Variables shared between interrupts and the main program are marked `volatile`.
- **Button debouncing:** switch bounce is removed in software, and a press is accepted only if more than 110 ms have passed since the previous one.
- **LED queue:** the randomly chosen LEDs are stored in a list, so the player can fall behind and the presses are still checked in the right order.
- **Randomness:** the random seed is read from a floating analog pin (A0) at power-up and from `micros()` at the start of each game.
- **Sounds per LED:** the `freq[]` array holds a frequency for each LED (a D major chord), and the end of the game has its own low tone.

---

## Getting started

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. Open `Pelilogiikka/Pelilogiikka.ino` (the Arduino IDE requires the folder and the .ino file to have the same name), select **Arduino Uno** as the board and upload the program.

No external libraries are needed, only the Arduino core.

### Button test

The button module has its own test mode. Set `BUTTONS_TESTI` to `1` in `buttons.h`, upload the program and open the serial monitor (115200 baud). Each press prints `Nappia X painettu` ("button X pressed"), where X is the pin number (A0 = 14 … A4 = 18). When all five buttons have been pressed, it prints `TESTI OK`. Set the value back to `0` to play.

---

## What I learned

- Using timer and pin change interrupts at register level
- Debouncing switches in software
- Modular code structure and combining several people's code into one program
- Controlling a shift register and a 7-segment display with bitwise operations
- Assembling and testing the device on a breadboard

## Future improvements

- Saving high scores (EEPROM)
- Difficulty levels
- Implementing the light show without `delay()`, so the start button responds immediately after a game

---

## Authors

A four-person group project at OAMK. Each group member implemented one module.

**My part:** the game logic (`Pelilogiikka.ino`), combining all modules into a working whole, and building and testing the game on the breadboard.

## Use of AI

An AI assistant was used to help with code comments, writing the test program and the light show, and writing the documentation.
