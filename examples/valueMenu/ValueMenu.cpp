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

int32_t dmxAddress = 1;
int32_t brightness = 7;
int32_t speed = 25;

MenuObject mainMenu("MAIN");
MenuObject addressMenu("Addr");
MenuObject addressValue("");
MenuObject brightnessMenu("bRtn");
MenuObject brightnessValue("");
MenuObject speedMenu("SPEE");
MenuObject speedValue("");
MenuObject infoMenu("INFO");

MenuManager menu(&tm1637, &mainMenu);

void onValueChange(MenuManager& manager, MenuObject* item, int32_t value) {
  Serial.print("Changed ");
  Serial.print(item ? item->getName() : "value");
  Serial.print(" to ");
  Serial.println(value);
}

void setup() {
  Serial.begin(115200);
  tm1637.setupDisplay(true, 4);

  addressValue.bindValue(&dmxAddress, 1, 512, 1, "A%03ld");
  brightnessValue.bindValue(&brightness, 0, 7, 1, "b%3ld");
  speedValue.bindValue(&speed, 0, 100, 5, "S%03ld");

  mainMenu.addSubMenu(&addressMenu);
    addressMenu.addSubMenu(&addressValue);

  mainMenu.addSubMenu(&brightnessMenu);
    brightnessMenu.addSubMenu(&brightnessValue);

  mainMenu.addSubMenu(&speedMenu);
    speedMenu.addSubMenu(&speedValue);

  mainMenu.addSubMenu(&infoMenu);

  menu.setOnValueChangeCallback(onValueChange);
  menu.configureDisplayTimeout(30000);                 // Blank after 30 seconds.
  menu.configureIdleJump(60000, MENU_IDLE_RESET_TO_ROOT); // Return to root after 60 seconds.
  menu.showCurrentMenu();
}

void loop() {
  menu.tick();

  uint32_t pressed = buttons.tick();
  if (!pressed) {
    return;
  }

  if (menu.getCurrentMenu() && menu.getCurrentMenu()->isValueItem()) {
    if (pressed == UP) {
      menu.incrementCurrentValue();
    } else if (pressed == DOWN) {
      menu.decrementCurrentValue();
    } else if (pressed == ENTER || pressed == BACK) {
      menu.exitMenu();
    }
    delay(180);
    return;
  }

  switch (pressed) {
    case ENTER:
      menu.enterMenu();
      break;
    case BACK:
      menu.exitMenu();
      break;
    case UP:
      menu.nextItem();
      break;
    case DOWN:
      menu.previousItem();
      break;
  }

  delay(180);
}
