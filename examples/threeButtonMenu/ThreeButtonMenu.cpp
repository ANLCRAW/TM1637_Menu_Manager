#include <Arduino.h>
#include <TM1637.h>
#include <TM16xxButtons.h>
#include <tm1637menuManager.h>
#include <tm1637menuObject.h>

#define CLK 26
#define DIO 25

#define SELECT 0x01
#define UP     0x02
#define DOWN   0x200

TM1637 tm1637(CLK, DIO);
TM16xxButtons buttons(&tm1637);

int32_t dimmer = 100;

MenuObject mainMenu("MAIN");
MenuObject dimMenu("dInn");
MenuObject dimValue("");
MenuObject autoMenu("AuTo");
MenuObject staticMenu("STAT");

MenuManager menu(&tm1637, &mainMenu);

void setup() {
  tm1637.setupDisplay(true, 4);

  dimValue.bindValue(&dimmer, 0, 100, 1, "%3ldP");

  mainMenu.addSubMenu(&dimMenu);
    dimMenu.addSubMenu(&dimValue);
  mainMenu.addSubMenu(&autoMenu);
  mainMenu.addSubMenu(&staticMenu);

  // 3-button UI: SELECT enters, UP/DOWN navigate or edit.
  // To go back from a submenu, press SELECT while a value item is selected.
  menu.showCurrentMenu();
}

void loop() {
  uint32_t pressed = buttons.tick();
  if (!pressed) {
    return;
  }

  MenuObject* current = menu.getCurrentMenu();
  if (current && current->isValueItem()) {
    if (pressed == UP) menu.incrementCurrentValue();
    if (pressed == DOWN) menu.decrementCurrentValue();
    if (pressed == SELECT) menu.exitMenu();
  } else {
    if (pressed == SELECT) menu.enterMenu();
    if (pressed == UP) menu.nextItem();
    if (pressed == DOWN) menu.previousItem();
  }

  delay(180);
}
