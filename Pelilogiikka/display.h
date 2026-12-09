#ifndef DISPLAY_H
#define DISPLAY_H
 
// Alustaa näytön ohjaukseen tarvittavat pinnit
void initDisplay();
 
// Näyttää annetun luvun (0-99) kaksinumeroisessa 7-segmenttinäytössä
void showNumber(int number);
 
#endif