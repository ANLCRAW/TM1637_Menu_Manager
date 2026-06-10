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

#define DEBOUNCE_DELAY 200
#define MAX_PRINTVALUE 99

char screenData[8];
uint8_t printValue = 1;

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

void setScreenData(const char* format, uint8_t dotPos = 0, uint8_t value = 0) {
  snprintf(screenData, sizeof(screenData), format, value);
  menuManager.showText(screenData, dotPos);
}

void setup() {
  tm1637.setupDisplay(true, 3);

  mainMenu.addSubMenu(&main0);
    main0.addSubMenu(&sub01);

  mainMenu.addSubMenu(&main1);
    main1.addSubMenu(&sub10);
    main1.addSubMenu(&sub11);
      sub11.addSubMenu(&subsub0);
      sub11.addSubMenu(&subsub1);
        subsub1.addSubMenu(&valueMenu);

  menuManager.showCurrentMenu();
}

void loop() {
  uint32_t pressed = buttons.tick();

  if (menuManager.getCurrentMenu() == &valueMenu) {
    if (pressed == UP) {
      printValue = (printValue % MAX_PRINTVALUE) + 1;
      menuManager.forceRefresh();
    } else if (pressed == DOWN) {
      printValue = (printValue == 1) ? MAX_PRINTVALUE : printValue - 1;
      menuManager.forceRefresh();
    } else if (pressed == ENTER) {
      menuManager.exitMenu();
      delay(DEBOUNCE_DELAY);
      return;
    }

    setScreenData("u=%2u", 0, printValue);
    if (pressed) delay(DEBOUNCE_DELAY);
    return;
  }

  switch (pressed) {
    case MENU:
      menuManager.enterMenu();
      delay(DEBOUNCE_DELAY);
      break;

    case ENTER:
      menuManager.exitMenu();
      delay(DEBOUNCE_DELAY);
      break;

    case UP:
      menuManager.nextItem();
      delay(DEBOUNCE_DELAY);
      break;

    case DOWN:
      menuManager.previousItem();
      delay(DEBOUNCE_DELAY);
      break;
  }
}
