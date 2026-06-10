#include <Arduino.h>
#include <TM1637.h>
#include <TM16xxButtons.h>
#include <tm1637menuManager.h>
#include <tm1637menuObject.h>

// =============================================================
// TM1637 Menu Manager v2.0.2
// Backwards-compatible stop-before-wrap example
// =============================================================
// The new preferred way is to configure wrap directly in bindValue():
//   value.bindValue(&x, 1, 512, 1, "A%03ld", true, true, true);
//
// The older v2.0.2 helpers still exist and are shown here:
//   value.setValueWrap(true);
//   value.configureValueStopBeforeWrap(true, true);
// =============================================================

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

MenuManager menu(&tm1637, &mainMenu);

void setup() {
  tm1637.setupDisplay(true, 4);

  // Keep old style working. Pass false for valueWrap so the helper calls below
  // clearly show what each function does.
  addressValue.bindValue(&dmxAddress, 1, 512, 1, "A%03ld", false);

  // Enable wrap.
  addressValue.setValueWrap(true);

  // Stop at both ends while the button is held.
  // Example: hold UP -> stops at A512. Release UP. Press UP again -> wraps to A001.
  addressValue.configureValueStopBeforeWrap(true, true);

  mainMenu.addSubMenu(&addressMenu);
    addressMenu.addSubMenu(&addressValue);

  menu.configureButtonInput(&buttons, ENTER, BACK, UP, DOWN);
  menu.configureButtonRepeat(350, 80);
  menu.showCurrentMenu();
}

void loop() {
  uint32_t now = millis();
  menu.tick(now);
  menu.updateButtonsNonBlocking(now);
}
