#include <Arduino.h>
#include <TM1637.h>
#include <TM16xxButtons.h>
#include <TM16xxDisplay.h>
#include <tm1637menuManager.h>
#include <tm1637menuObject.h>

#define CLK 26
#define DIO 25

#define ENTER 0x01
#define MENU  0x100
#define UP    0x02
#define DOWN  0x200

#define DEBOUNCE_DELAY 180

int32_t printValue = 1;

TM1637 tm1637(CLK, DIO);
TM16xxButtons buttons(&tm1637);
TM16xxDisplay display(&tm1637, 4);

MenuObject mainMenu("MAIN");
MenuObject main0("nn 0");
MenuObject sub01("Sub0");
MenuObject main1("nn 1");
MenuObject sub10("Sub0", 2);
MenuObject sub11("Sub1", 2);
MenuObject subsub0("SS 0", 4);
MenuObject subsub1("SS 1", 4);
MenuObject valueMenu("");

MenuManager menuManager(&tm1637, &mainMenu);

void setup() {
  tm1637.setupDisplay(true, 3);

  valueMenu.bindValue(&printValue, 1, 99, 1, "u=%2ld");

  mainMenu.addSubMenu(&main0);
    main0.addSubMenu(&sub01);

  mainMenu.addSubMenu(&main1);
    main1.addSubMenu(&sub10);
    main1.addSubMenu(&sub11);
      sub11.addSubMenu(&subsub0);
      sub11.addSubMenu(&subsub1);
        subsub1.addSubMenu(&valueMenu);

  menuManager.configureDisplayTimeout(30000);
  menuManager.showCurrentMenu();
}

void loop() {
  menuManager.tick();

  uint32_t pressed = buttons.tick();
  if (!pressed) {
    return;
  }

  if (menuManager.getCurrentMenu() && menuManager.getCurrentMenu()->isValueItem()) {
    if (pressed == UP) {
      menuManager.incrementCurrentValue();
    } else if (pressed == DOWN) {
      menuManager.decrementCurrentValue();
    } else if (pressed == ENTER) {
      menuManager.exitMenu();
    }

    delay(DEBOUNCE_DELAY);
    return;
  }

  switch (pressed) {
    case MENU:
      menuManager.enterMenu();
      break;

    case ENTER:
      menuManager.exitMenu();
      break;

    case UP:
      menuManager.nextItem();
      break;

    case DOWN:
      menuManager.previousItem();
      break;
  }

  delay(DEBOUNCE_DELAY);
}
