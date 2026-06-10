#include <Arduino.h>
#include <string.h>
#include <TM1637.h>
#include <TM16xxButtons.h>
#include <tm1637menuManager.h>
#include <tm1637menuObject.h>

// v2.1.0 example: lightweight storage binding.
// The callbacks shown here use RAM so the example compiles everywhere.
// In a real ESP32 project, the callbacks can wrap Preferences/NVS.
// In an AVR project, they can wrap EEPROM.

#define CLK_PIN 26
#define DIO_PIN 25

#define BTN_ENTER 0x01
#define BTN_BACK  0x100
#define BTN_UP    0x02
#define BTN_DOWN  0x200

TM1637 display(CLK_PIN, DIO_PIN);
TM16xxButtons buttons(&display);

int32_t savedAddress = 100;
int32_t dmxAddress = 1;

bool loadSetting(const char* key, int32_t& valueOut) {
  if (strcmp(key, "dmx") == 0) {
    valueOut = savedAddress;
    return true;
  }
  return false;
}

bool saveSetting(const char* key, int32_t value) {
  if (strcmp(key, "dmx") == 0) {
    savedAddress = value;
    return true;
  }
  return false;
}

MenuObject mainMenu("MAIN");
MenuObject addressMenu("Addr");
MenuObject addressValue("");

MenuManager menu(&display, &mainMenu);

void setup() {
  display.setupDisplay(true, 7);

  addressValue.bindValue(&dmxAddress, 1, 512, 1, "A%03ld", true, true, true);
  addressValue.bindStorage("dmx", loadSetting, saveSetting, true); // true = load now

  mainMenu.addSubMenu(&addressMenu);
  addressMenu.addSubMenu(&addressValue);

  menu.configureButtonInput(&buttons, BTN_ENTER, BTN_BACK, BTN_UP, BTN_DOWN);
  menu.showCurrentMenu();
}

void loop() {
  menu.tick();
  menu.updateButtonsNonBlocking();

  // Save only when the value is dirty. This is non-blocking for the menu.
  if (addressValue.isValueDirty()) {
    addressValue.saveValueToStorage();
  }
}
