#include <Arduino.h>
#include <TM1637.h>
#include <TM16xxButtons.h>
#include <tm1637menuManager.h>
#include <tm1637menuObject.h>

// v2.1.0 example: automatic storage with no project-side save code.
// ESP32: values are stored in NVS/Preferences.
// Arduino/AVR: values are stored in EEPROM records.
//
// Commands:
// - ENTER opens a menu/value item.
// - BACK leaves the current menu/value item.
// - UP/DOWN scroll menus or change the selected value.
// - When a dirty value item is left, the library saves it silently.
// - Optional SAVE feedback is enabled with configureShowTemporaryMessageOnSave().

#define CLK_PIN 26
#define DIO_PIN 25

#define BTN_ENTER 0x01
#define BTN_BACK  0x100
#define BTN_UP    0x02
#define BTN_DOWN  0x200

TM1637 display(CLK_PIN, DIO_PIN);
TM16xxButtons buttons(&display);

int32_t dmxAddress = 1;
int32_t brightness = 7;
int32_t pixelFlip = 0;

MenuObject mainMenu("MAIN");
MenuObject addressMenu("Addr");
MenuObject addressValue("", MENU_DOT_DMX);
MenuObject brightnessMenu("bRtn");
MenuObject brightnessValue("");
MenuObject flipMenu("FLIP");
MenuObject flipValue("");

MenuManager menu(&display, &mainMenu);

void setupMenu() {
  mainMenu.addSubMenu(&addressMenu);
  addressMenu.addSubMenu(&addressValue);

  mainMenu.addSubMenu(&brightnessMenu);
  brightnessMenu.addSubMenu(&brightnessValue);

  mainMenu.addSubMenu(&flipMenu);
  flipMenu.addSubMenu(&flipValue);

  addressValue.bindValue(&dmxAddress, 1, 512, 1, "A%03ld", true, true, true);
  brightnessValue.bindValue(&brightness, 0, 7, 1, "b%03ld", true, true, true);
  flipValue.bindValue(&pixelFlip, 0, 1, 1, "F%03ld", true, true, true);
}

void setup() {
  display.setupDisplay(true, 7);

  setupMenu();

  menu.configureButtonInput(&buttons, BTN_ENTER, BTN_BACK, BTN_UP, BTN_DOWN);
  menu.configureButtonRepeat(450, 120);

  // Enable automatic storage after the menu tree and bindValue() calls exist.
  // Default namespace is "tm1637menu". Stored values are loaded immediately.
  menu.configureUseStorage(true);

  // Optional: show SAVE for 700 ms after a dirty value is saved.
  // Leave this line out if you want saving to be completely silent.
  menu.configureShowTemporaryMessageOnSave("SAVE", 700, MENU_DOT_NONE);

  menu.showCurrentMenu();
}

void loop() {
  menu.tick();
  menu.updateButtonsNonBlocking();
}
