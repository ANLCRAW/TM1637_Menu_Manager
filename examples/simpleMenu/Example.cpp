#include <Arduino.h>
#include <TM1637.h>
#include <tm1637menuManager.h>
#include <tm1637menuObject.h>

// Create TM1637 display
TM1637 display(26, 25); // CLK, DIO

// Create menu objects
MenuObject mainMenu("MAIN");
MenuObject settingsMenu("SET ");
MenuObject aboutMenu("INFO");
MenuObject brightnessMenu("bRtn");
MenuObject volumeMenu("VOL ");

// Create MenuManager
MenuManager menu(&display, &mainMenu);

void setup() {
  display.begin();
  display.setupDisplay(true, 7);

  // Build menu structure once.
  mainMenu.addSubMenu(&settingsMenu);
    settingsMenu.addSubMenu(&brightnessMenu);
    settingsMenu.addSubMenu(&volumeMenu);

  mainMenu.addSubMenu(&aboutMenu);

  menu.showCurrentMenu();
}

void loop() {
  // Connect these calls to your button handler:
  // menu.nextItem();
  // menu.previousItem();
  // menu.enterMenu();
  // menu.exitMenu();
}
