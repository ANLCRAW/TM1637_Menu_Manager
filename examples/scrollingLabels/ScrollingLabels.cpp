#include <Arduino.h>
#include <TM1637.h>
#include <TM16xxButtons.h>
#include <tm1637menuManager.h>
#include <tm1637menuObject.h>

// v2.1.0 example: automatic non-blocking scrolling for labels longer than 4 characters.
// No delay() is used. menu.tick() handles the scroll timing.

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
MenuObject manufacturerMenu("ANLC-LED-CONTROLLER"); // longer than 4 chars
MenuObject firmwareMenu("FIRMWARE-2.1.0");          // longer than 4 chars

MenuManager menu(&display, &mainMenu);

void setup() {
  display.setupDisplay(true, 7);

  mainMenu.addSubMenu(&addressMenu);
  mainMenu.addSubMenu(&manufacturerMenu);
  mainMenu.addSubMenu(&firmwareMenu);

  menu.configureButtonInput(&buttons, BTN_ENTER, BTN_BACK, BTN_UP, BTN_DOWN);
  menu.configureButtonRepeat(450, 120);
  menu.configureScrollingLabels(300, true); // intervalMs, enabled
  menu.showCurrentMenu();
}

void loop() {
  menu.tick();
  menu.updateButtonsNonBlocking();

  // Your DMX / Art-Net / LED code can keep running here.
}
