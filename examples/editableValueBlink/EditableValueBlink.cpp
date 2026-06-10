#include <Arduino.h>
#include <TM1637.h>
#include <TM16xxButtons.h>
#include <tm1637menuManager.h>
#include <tm1637menuObject.h>

// v2.1.0 example: blink the value while it is selected/editable.
// ENTER opens the value item, UP/DOWN edit it, ENTER/BACK exits it.

#define CLK_PIN 26
#define DIO_PIN 25

#define BTN_ENTER 0x01
#define BTN_BACK  0x100
#define BTN_UP    0x02
#define BTN_DOWN  0x200

TM1637 display(CLK_PIN, DIO_PIN);
TM16xxButtons buttons(&display);

int32_t dmxAddress = 1;

MenuObject mainMenu("MAIN");
MenuObject addressMenu("Addr");
MenuObject addressValue("");

MenuManager menu(&display, &mainMenu);

void setup() {
  display.setupDisplay(true, 7);

  addressValue.bindValue(&dmxAddress, 1, 512, 1, "A%03ld", true, true, true);

  mainMenu.addSubMenu(&addressMenu);
  addressMenu.addSubMenu(&addressValue);

  menu.configureButtonInput(&buttons, BTN_ENTER, BTN_BACK, BTN_UP, BTN_DOWN);
  menu.configureEditableValueBlink(350, true); // intervalMs, enabled
  menu.showCurrentMenu();
}

void loop() {
  menu.tick();
  menu.updateButtonsNonBlocking();
}
