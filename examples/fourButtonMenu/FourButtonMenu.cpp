#include <Arduino.h>
#include <TM1637.h>
#include <TM16xxButtons.h>
#include <tm1637menuManager.h>
#include <tm1637menuObject.h>

#define CLK 26
#define DIO 25

#define ENTER 0x01
#define BACK  0x100
#define UP    0x02
#define DOWN  0x200

TM1637 tm1637(CLK, DIO);
TM16xxButtons buttons(&tm1637);

int32_t address = 1;
int32_t mode = 0;

MenuObject mainMenu("MAIN");
MenuObject addressMenu("Addr");
MenuObject addressValue("");
MenuObject modeMenu("nnod");
MenuObject modeValue("");
MenuObject infoMenu("INFO");

MenuManager menu(&tm1637, &mainMenu);

void setup() {
  tm1637.setupDisplay(true, 5);

  addressValue.bindValue(&address, 1, 512, 1, "A%03ld");
  modeValue.bindValue(&mode, 0, 9, 1, "n%3ld");

  mainMenu.addSubMenu(&addressMenu);
    addressMenu.addSubMenu(&addressValue);
  mainMenu.addSubMenu(&modeMenu);
    modeMenu.addSubMenu(&modeValue);
  mainMenu.addSubMenu(&infoMenu);

  menu.setNavigationWrap(false); // Stop at the first/last item instead of wrapping.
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
    if (pressed == ENTER || pressed == BACK) menu.exitMenu();
  } else {
    if (pressed == ENTER) menu.enterMenu();
    if (pressed == BACK) menu.exitMenu();
    if (pressed == UP) menu.nextItem();
    if (pressed == DOWN) menu.previousItem();
  }

  delay(180);
}
