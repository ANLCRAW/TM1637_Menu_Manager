#include <Arduino.h>
#include <TM1637.h>
#include <TM16xxButtons.h>
#include <tm1637menuManager.h>
#include <tm1637menuObject.h>

// v2.1.0 example: use named dot helpers instead of raw masks like 0x01.

#define CLK_PIN 26
#define DIO_PIN 25

#define BTN_ENTER 0x01
#define BTN_BACK  0x100
#define BTN_UP    0x02
#define BTN_DOWN  0x200

TM1637 display(CLK_PIN, DIO_PIN);
TM16xxButtons buttons(&display);

bool dmxPresent = true;

MenuObject mainMenu("MAIN");
MenuObject dmxMenu("dMX ", MENU_DOT_DMX);                // named DMX dot mask
MenuObject statusMenu("STAT", MenuManager::dotFromPosition(4)); // right-most dot

MenuManager menu(&display, &mainMenu);

void setup() {
  display.setupDisplay(true, 7);

  mainMenu.addSubMenu(&dmxMenu);
  mainMenu.addSubMenu(&statusMenu);

  menu.configureButtonInput(&buttons, BTN_ENTER, BTN_BACK, BTN_UP, BTN_DOWN);

  // Blink the named DMX dot whenever dmxPresent is true.
  menu.configureBlinkingDot(MENU_DOT_DMX, 500, true, &dmxPresent, true);
  menu.showCurrentMenu();
}

void loop() {
  menu.tick();
  menu.updateButtonsNonBlocking();
}
