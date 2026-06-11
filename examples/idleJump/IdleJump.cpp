/*
  TM1637 Menu Manager v2.1.1 - configureIdleJump example

  Shows how to keep the loop non-blocking while the menu automatically returns
  to root, blanks the display, or jumps to a specific menu after no activity.

  Commands used:
    menu.configureIdleJump(10000, MENU_IDLE_RESET_TO_ROOT);
    menu.configureIdleJump(10000, MENU_IDLE_JUMP_TO_MENU, &infoMenu);
    menu.clearIdleJump();
    menu.tick();
    menu.notifyActivity();
*/

#include <Arduino.h>
#include <TM1637.h>
#include <TM16xxButtons.h>
#include <tm1637menuManager.h>
#include <tm1637menuObject.h>

#define CLK_PIN 26
#define DIO_PIN 25

#define BTN_ENTER 0x01
#define BTN_BACK  0x100
#define BTN_UP    0x02
#define BTN_DOWN  0x200

TM1637 display(CLK_PIN, DIO_PIN);
TM16xxButtons buttons(&display);

MenuObject mainMenu("MAIN");
MenuObject addressMenu("Addr");
MenuObject addressValue("");
MenuObject dimmerMenu("dInn");
MenuObject dimmerValue("");
MenuObject infoMenu("INFo");
MenuObject versionInfo("2.11");

MenuManager menu(&display, &mainMenu);

int32_t dmxAddress = 1;
int32_t dimmer = 255;

void setupMenu() {
  mainMenu.addSubMenu(&addressMenu);
    addressMenu.addSubMenu(&addressValue);

  mainMenu.addSubMenu(&dimmerMenu);
    dimmerMenu.addSubMenu(&dimmerValue);

  mainMenu.addSubMenu(&infoMenu);
    infoMenu.addSubMenu(&versionInfo);

  addressValue.bindValue(&dmxAddress, 1, 512, 1, "A%03ld", true, true, true);
  dimmerValue.bindValue(&dimmer, 0, 255, 1, "d%03ld", true, true, true);
}

void setup() {
  display.setupDisplay(true, 7);
  setupMenu();

  menu.configureButtonInput(&buttons, BTN_ENTER, BTN_BACK, BTN_UP, BTN_DOWN);
  menu.configureButtonRepeat(450, 120);

  // Option 1: after 10 seconds without button activity, return to MAIN.
  menu.configureIdleJump(10000, MENU_IDLE_RESET_TO_ROOT);

  // Option 2: jump to another menu instead, for example an info/status page.
  // menu.configureIdleJump(10000, MENU_IDLE_JUMP_TO_MENU, &infoMenu);

  // Option 3: blank the display after idle time.
  // menu.configureIdleJump(10000, MENU_IDLE_DARK_SCREEN);

  // Disable idle jump again:
  // menu.clearIdleJump();

  menu.showCurrentMenu();
}

void loop() {
  menu.tick();                    // required for idle jump timing
  menu.updateButtonsNonBlocking(); // calls notifyActivity() internally

  // Other non-blocking project code can run here.
  // If an external event should count as activity, call:
  // menu.notifyActivity();
}
