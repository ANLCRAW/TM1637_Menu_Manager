#include <Arduino.h>
#include <TM1637.h>
#include <TM16xxButtons.h>
#include <tm1637menuManager.h>
#include <tm1637menuObject.h>

// v2.1.0 example: built-in save-on-leave storage.
// The sketch does not call saveValueToStorage() itself.
//
// ESP32: configureUseStorage(true) stores values in NVS/Preferences.
// Arduino/AVR: configureUseStorage(true) stores values in EEPROM records.
//
// The library saves only when a value is dirty and the user leaves the value
// item. This avoids flash/EEPROM writes on every UP/DOWN repeat.

#define CLK_PIN 26
#define DIO_PIN 25

#define BTN_ENTER 0x01
#define BTN_BACK  0x100
#define BTN_UP    0x02
#define BTN_DOWN  0x200

TM1637 display(CLK_PIN, DIO_PIN);
TM16xxButtons buttons(&display);

int32_t dmxAddress = 1;

MenuObject mainMenu("MAIN");
MenuObject addressMenu("Addr");
MenuObject addressValue("", MENU_DOT_DMX);

MenuManager menu(&display, &mainMenu);

void setup() {
  display.setupDisplay(true, 7);

  mainMenu.addSubMenu(&addressMenu);
  addressMenu.addSubMenu(&addressValue);

  addressValue.bindValue(&dmxAddress, 1, 512, 1, "A%03ld", true, true, true);

  menu.configureButtonInput(&buttons, BTN_ENTER, BTN_BACK, BTN_UP, BTN_DOWN);

  // Load stored values now and save dirty values automatically on value exit.
  menu.configureUseStorage(true);

  // Optional feedback. Remove this line for completely silent saving.
  menu.configureShowTemporaryMessageOnSave("SAVE", 700);

  menu.showCurrentMenu();
}

void loop() {
  menu.tick();
  menu.updateButtonsNonBlocking();
}
