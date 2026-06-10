#include <Arduino.h>
#include <TM1637.h>
#include <TM16xxButtons.h>
#include <tm1637menuManager.h>
#include <tm1637menuObject.h>

// =============================================================
// TM1637 Menu Manager v2.0.2
// Non-blocking blinking dot example
// =============================================================
// This example shows two supported ways to control the blinking dot:
//
// 1) Pointer driven, recommended for DMX-present style flags:
//      menu.configureBlinkingDot(0x01, 500, true, &dmxPresent, true);
//
//    The menu reads dmxPresent inside menu.tick().
//    When dmxPresent == true, the dot blinks every 500 ms.
//    When dmxPresent == false, the dot is off.
//    The final true keeps the dot blinking while the display is sleeping.
//
// 2) Loop driven:
//      menu.configureBlinkingDot(0x01, 500, true);
//      menu.setBlinkingDotEnabled(dmxPresent);
//
//    Since this v2.0.2 patch, setBlinkingDotEnabled() is safe to call every
//    loop. It only resets the blink timer when the enabled state changes.
// =============================================================

#define CLK 26
#define DIO 25

#define ENTER 0x01
#define BACK  0x100
#define UP    0x02
#define DOWN  0x200

TM1637 tm1637(CLK, DIO);
TM16xxButtons buttons(&tm1637);

bool dmxPresent = false;
uint32_t lastDmxSimulationMs = 0;

MenuObject mainMenu("MAIN");
MenuObject addressMenu("Addr");
MenuObject infoMenu("INFO");

MenuManager menu(&tm1637, &mainMenu);

void setup() {
  tm1637.setupDisplay(true, 4);

  mainMenu.addSubMenu(&addressMenu);
  mainMenu.addSubMenu(&infoMenu);

  menu.configureButtonInput(&buttons, ENTER, BACK, UP, DOWN);

  // Dot mask 0x01 is the right-most dot/colon bit on many TM1637 displays.
  // Change the mask if your module uses another dot bit.
  // Arguments:
  //   0x01        dot mask
  //   500         blink interval in ms
  //   true        start with dot on
  //   &dmxPresent live enable condition
  //   true        keep blinking while the menu display is asleep
  menu.configureBlinkingDot(0x01, 500, true, &dmxPresent, true);

  // Optional: after 15 seconds without button activity, blank the display.
  // Because blinkWhenSleep is true, the dot can still blink on the blank screen
  // while dmxPresent is true.
  menu.configureDisplayTimeout(15000);

  menu.showCurrentMenu();
}

void loop() {
  const uint32_t now = millis();

  // Simulate DMX signal present/missing every 5 seconds.
  // In a real project, set dmxPresent from your DMX/RDM/Art-Net/sACN receiver.
  if (now - lastDmxSimulationMs >= 5000) {
    lastDmxSimulationMs = now;
    dmxPresent = !dmxPresent;
  }

  // menu.tick() handles blinking and display sleep. No delay() and no manual
  // 500 ms timer are needed here.
  menu.tick(now);
  menu.updateButtonsNonBlocking(now);

  // Alternative loop-driven style, also valid:
  // menu.setBlinkingDotEnabled(dmxPresent);
}
