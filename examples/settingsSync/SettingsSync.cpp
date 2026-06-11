#include <Arduino.h>
#include <string.h>
#include <TM1637.h>
#include <TM16xxButtons.h>
#include <tm1637menuManager.h>
#include <tm1637menuObject.h>

// v2.1.0 example: synchronize menu values with a project settings struct.

#define CLK_PIN 26
#define DIO_PIN 25

#define BTN_ENTER 0x01
#define BTN_BACK  0x100
#define BTN_UP    0x02
#define BTN_DOWN  0x200

struct ProjectSettings {
  int32_t dmxAddress;
  int32_t brightness;
  int32_t speed;

  ProjectSettings(int32_t address = 1, int32_t bright = 7, int32_t speedValue = 25)
    : dmxAddress(address), brightness(bright), speed(speedValue) {}
};

ProjectSettings settings;
ProjectSettings storedSettings(10, 5, 30);

bool loadSetting(const char* key, int32_t& valueOut) {
  if (strcmp(key, "address") == 0) { valueOut = storedSettings.dmxAddress; return true; }
  if (strcmp(key, "bright") == 0) { valueOut = storedSettings.brightness;  return true; }
  if (strcmp(key, "speed") == 0)   { valueOut = storedSettings.speed;       return true; }
  return false;
}

bool saveSetting(const char* key, int32_t value) {
  if (strcmp(key, "address") == 0) { storedSettings.dmxAddress = value; return true; }
  if (strcmp(key, "bright") == 0)  { storedSettings.brightness = value;  return true; }
  if (strcmp(key, "speed") == 0)   { storedSettings.speed = value;       return true; }
  return false;
}

TM1637 display(CLK_PIN, DIO_PIN);
TM16xxButtons buttons(&display);

MenuObject mainMenu("MAIN");
MenuObject addressMenu("Addr"), addressValue("");
MenuObject brightnessMenu("bRtn"), brightnessValue("");
MenuObject speedMenu("SPEE"), speedValue("");

MenuManager menu(&display, &mainMenu);

void setup() {
  display.setupDisplay(true, 7);

  addressValue.bindValue(&settings.dmxAddress, 1, 512, 1, "A%03ld", true, true, true);
  brightnessValue.bindValue(&settings.brightness, 0, 7, 1, "b%3ld", false);
  speedValue.bindValue(&settings.speed, 1, 100, 1, "S%03ld", false);

  addressValue.bindStorage("address", loadSetting, saveSetting);
  brightnessValue.bindStorage("bright", loadSetting, saveSetting);
  speedValue.bindStorage("speed", loadSetting, saveSetting);

  mainMenu.addSubMenu(&addressMenu); addressMenu.addSubMenu(&addressValue);
  mainMenu.addSubMenu(&brightnessMenu); brightnessMenu.addSubMenu(&brightnessValue);
  mainMenu.addSubMenu(&speedMenu); speedMenu.addSubMenu(&speedValue);

  menu.configureButtonInput(&buttons, BTN_ENTER, BTN_BACK, BTN_UP, BTN_DOWN);
  menu.loadAllValuesFromStorage();
  menu.showCurrentMenu();
}

void loop() {
  menu.tick();
  menu.updateButtonsNonBlocking();
}
