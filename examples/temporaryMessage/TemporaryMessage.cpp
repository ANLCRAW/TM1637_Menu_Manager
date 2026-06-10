#include <Arduino.h>
#include <TM1637.h>
#include <TM16xxButtons.h>
#include <tm1637menuManager.h>
#include <tm1637menuObject.h>

// v2.1.0 example: show temporary messages such as SAVE, Err, or done
// without blocking loop() and without delay().

#define CLK_PIN 26
#define DIO_PIN 25

#define BTN_ENTER 0x01
#define BTN_BACK  0x100
#define BTN_UP    0x02
#define BTN_DOWN  0x200

TM1637 display(CLK_PIN, DIO_PIN);
TM16xxButtons buttons(&display);

int32_t brightness = 7;

MenuObject mainMenu("MAIN");
MenuObject brightnessMenu("bRtn");
MenuObject brightnessValue("");

MenuManager menu(&display, &mainMenu);

void onLeave(MenuManager& manager, MenuObject* item) {
  if (item == &brightnessMenu) {
    manager.showTemporaryMessage("SAVE", 900, MENU_DOT_NONE, true);
  }
}

void setup() {
  display.setupDisplay(true, 7);

  brightnessValue.bindValue(&brightness, 0, 7, 1, "b%3ld", false);

  mainMenu.addSubMenu(&brightnessMenu);
  brightnessMenu.addSubMenu(&brightnessValue);

  menu.configureButtonInput(&buttons, BTN_ENTER, BTN_BACK, BTN_UP, BTN_DOWN);
  menu.setOnLeaveCallback(onLeave);
  menu.showCurrentMenu();
}

void loop() {
  menu.tick();
  menu.updateButtonsNonBlocking();
}
