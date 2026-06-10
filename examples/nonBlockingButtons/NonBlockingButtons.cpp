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

MenuObject mainMenu("MAIN");
MenuObject addressMenu("Addr");
MenuObject addressValue("");
MenuObject infoMenu("INFO");

MenuManager menu(&tm1637, &mainMenu);

void setup() {
  tm1637.setupDisplay(true, 4);

  addressValue.bindValue(&dmxAddress, 1, 512, 1, "A%03ld");

  mainMenu.addSubMenu(&addressMenu);
    addressMenu.addSubMenu(&addressValue);
  mainMenu.addSubMenu(&infoMenu);

  // v2.0.2: built-in non-blocking button handling.
  // ENTER and BACK are edge-triggered: they only fire once until released.
  // UP and DOWN repeat while held.
  menu.configureButtonInput(&buttons, ENTER, BACK, UP, DOWN);
  menu.configureButtonRepeat(450, 120); // first repeat, repeat speed in ms

  menu.showCurrentMenu();
}

void loop() {
  menu.tick();
  menu.updateButtonsNonBlocking();

  // Your LED, DMX, Art-Net, sACN, webserver, or sensor code can keep running here.
  // No delay() is used.
}
