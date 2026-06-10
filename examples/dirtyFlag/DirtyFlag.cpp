#include <Arduino.h>
#include <string.h>
#include <TM1637.h>
#include <TM16xxButtons.h>
#include <tm1637menuManager.h>
#include <tm1637menuObject.h>

// v2.1.0 example: use dirty flags for save-on-change workflows.

#define CLK_PIN 26
#define DIO_PIN 25

#define BTN_ENTER 0x01
#define BTN_BACK  0x100
#define BTN_UP    0x02
#define BTN_DOWN  0x200

TM1637 display(CLK_PIN, DIO_PIN);
TM16xxButtons buttons(&display);

int32_t storedBrightness = 7;
int32_t brightness = 7;

bool loadSetting(const char* key, int32_t& valueOut) {
  if (strcmp(key, "brightness") != 0) return false;
  valueOut = storedBrightness;
  return true;
}

bool saveSetting(const char* key, int32_t value) {
  if (strcmp(key, "brightness") != 0) return false;
  storedBrightness = value;
  return true;
}

MenuObject mainMenu("MAIN");
MenuObject brightnessMenu("bRtn");
MenuObject brightnessValue("");

MenuManager menu(&display, &mainMenu);

void setup() {
  display.setupDisplay(true, 7);

  brightnessValue.bindValue(&brightness, 0, 7, 1, "b%3ld", false);
  brightnessValue.bindStorage("brightness", loadSetting, saveSetting, true);

  mainMenu.addSubMenu(&brightnessMenu);
  brightnessMenu.addSubMenu(&brightnessValue);

  menu.configureButtonInput(&buttons, BTN_ENTER, BTN_BACK, BTN_UP, BTN_DOWN);
  menu.configureBlinkingDot(MENU_DOT_4, 300, true, nullptr, false);
  menu.setBlinkingDotEnabled(false);
  menu.showCurrentMenu();
}

void loop() {
  menu.tick();
  menu.updateButtonsNonBlocking();

  // Show a small blinking dot while there are unsaved settings.
  menu.setBlinkingDotEnabled(brightnessValue.isValueDirty());

  // Example policy: save all dirty values every loop when needed.
  if (brightnessValue.isValueDirty()) {
    menu.saveAllDirtyValues();
    menu.showTemporaryMessage("SAVE", 500);
  }
}
