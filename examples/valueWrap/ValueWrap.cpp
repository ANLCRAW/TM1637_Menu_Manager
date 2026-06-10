#include <Arduino.h>
#include <TM1637.h>
#include <TM16xxButtons.h>
#include <tm1637menuManager.h>
#include <tm1637menuObject.h>

// =============================================================
// TM1637 Menu Manager v2.0.2
// Value wrap + pause-before-wrap example
// =============================================================
// This example shows the new bindValue() wrap arguments:
//
// bindValue(&value, min, max, step, format,
//           valueWrap,
//           pauseBeforeWrapAtMin,
//           pauseBeforeWrapAtMax);
//
// With pause-before-wrap enabled:
// - Hold UP until the value reaches MAX: it stops at MAX.
// - Release UP.
// - Press UP again: it wraps to MIN.
//
// This is useful for DMX addresses, modes, programs, colors, etc.
// It prevents accidental wrap while holding a button.
// =============================================================

#define CLK 26
#define DIO 25

// TM16xxButtons key masks. Change these for your board/key layout.
#define ENTER 0x01
#define BACK  0x100
#define UP    0x02
#define DOWN  0x200

TM1637 tm1637(CLK, DIO);
TM16xxButtons buttons(&tm1637);

int32_t dmxAddress = 1;
int32_t mode = 0;
int32_t dimmer = 100;

MenuObject mainMenu("MAIN");

MenuObject addressMenu("Addr");
MenuObject addressValue("");

MenuObject modeMenu("nnod");
MenuObject modeValue("");

MenuObject dimmerMenu("dInn");
MenuObject dimmerValue("");

MenuManager menu(&tm1637, &mainMenu);

void setup() {
  Serial.begin(115200);
  tm1637.setupDisplay(true, 4);

  // DMX address: wraps, but pauses at both ends.
  // A512 + held UP stays A512 until release. Next UP press wraps to A001.
  addressValue.bindValue(&dmxAddress, 1, 512, 1, "A%03ld",
                         true,   // valueWrap
                         true,   // pauseBeforeWrapAtMin
                         true);  // pauseBeforeWrapAtMax

  // Mode: simple wrap without pause. Useful for short mode lists.
  // 9 + UP immediately wraps to 0, 0 + DOWN immediately wraps to 9.
  modeValue.bindValue(&mode, 0, 9, 1, "n%3ld",
                      true,    // valueWrap
                      false,   // pauseBeforeWrapAtMin
                      false);  // pauseBeforeWrapAtMax

  // Dimmer: no wrap. It simply clamps between 0 and 100.
  dimmerValue.bindValue(&dimmer, 0, 100, 5, "d%03ld",
                        false); // valueWrap disabled, pause settings are ignored

  mainMenu.addSubMenu(&addressMenu);
    addressMenu.addSubMenu(&addressValue);

  mainMenu.addSubMenu(&modeMenu);
    modeMenu.addSubMenu(&modeValue);

  mainMenu.addSubMenu(&dimmerMenu);
    dimmerMenu.addSubMenu(&dimmerValue);

  // Built-in non-blocking buttons. No delay() is needed.
  // ENTER/BACK fire once per press cycle.
  // UP/DOWN repeat while held and use acceleration on value items.
  menu.configureButtonInput(&buttons, ENTER, BACK, UP, DOWN);
  menu.configureButtonRepeat(400, 100);

  menu.showCurrentMenu();
}

void loop() {
  const uint32_t now = millis();

  // Keep internal timers alive: blinking dots, display timeout, idle jump, etc.
  menu.tick(now);

  // Reads buttons and applies the correct menu action without blocking.
  menu.updateButtonsNonBlocking(now);

  // Put your own real-time code here: DMX, Art-Net, sACN, pixels, webserver, etc.
}
