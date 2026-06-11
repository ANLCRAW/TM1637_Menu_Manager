/*
  TM1637 Menu Manager v2.1.1 - getAccelerationSteps example

  Non-blocking value editing with long-press acceleration. No delay().

  Commands used:
    menu.getAccelerationSteps(heldMs, 500, 150, 10);
    menu.incrementCurrentValue(steps);
    menu.decrementCurrentValue(steps);
    menu.clearCurrentValueWrapLock();
*/

#include <Arduino.h>
#include <TM1637.h>
#include <tm1637menuManager.h>
#include <tm1637menuObject.h>

#define CLK_PIN 26
#define DIO_PIN 25

#define ENTER_PIN 32
#define BACK_PIN  33
#define UP_PIN    34
#define DOWN_PIN  35

TM1637 display(CLK_PIN, DIO_PIN);

MenuObject mainMenu("MAIN");
MenuObject addressMenu("Addr");
MenuObject addressValue("");

MenuManager menu(&display, &mainMenu);

int32_t dmxAddress = 1;

struct ButtonState {
  bool lastLevel = HIGH;
  bool held = false;
  uint32_t pressedAt = 0;
  uint32_t lastRepeatAt = 0;
};

ButtonState upButton;
ButtonState downButton;

void setupMenu() {
  mainMenu.addSubMenu(&addressMenu);
    addressMenu.addSubMenu(&addressValue);

  addressValue.bindValue(&dmxAddress, 1, 512, 1, "A%03ld", true, true, true);
}

void setup() {
  display.setupDisplay(true, 7);

  pinMode(ENTER_PIN, INPUT_PULLUP);
  pinMode(BACK_PIN, INPUT_PULLUP);
  pinMode(UP_PIN, INPUT_PULLUP);
  pinMode(DOWN_PIN, INPUT_PULLUP);

  setupMenu();
  menu.showCurrentMenu();
}

void handleRepeatButton(uint8_t pin, ButtonState& state, bool increase, uint32_t now) {
  bool level = digitalRead(pin);
  bool pressed = (level == LOW);

  if (pressed && !state.held) {
    state.held = true;
    state.pressedAt = now;
    state.lastRepeatAt = now;

    if (increase) menu.incrementCurrentValue(1);
    else          menu.decrementCurrentValue(1);
  }

  if (pressed && state.held) {
    uint32_t heldMs = now - state.pressedAt;
    uint16_t repeatMs = (heldMs < 500) ? 450 : 120;

    if (now - state.lastRepeatAt >= repeatMs) {
      state.lastRepeatAt = now;
      uint8_t steps = menu.getAccelerationSteps(heldMs, 500, 150, 10);

      if (increase) menu.incrementCurrentValue(steps);
      else          menu.decrementCurrentValue(steps);
    }
  }

  if (!pressed && state.held) {
    state.held = false;
    menu.clearCurrentValueWrapLock(); // allows pause-before-wrap after release
  }
}

void loop() {
  uint32_t now = millis();
  menu.tick(now);

  // Simple edge-triggered ENTER/BACK for this example.
  static bool lastEnter = HIGH;
  static bool lastBack = HIGH;
  bool enterLevel = digitalRead(ENTER_PIN);
  bool backLevel = digitalRead(BACK_PIN);

  if (lastEnter == HIGH && enterLevel == LOW) menu.enterMenu();
  if (lastBack == HIGH && backLevel == LOW) menu.exitMenu();

  lastEnter = enterLevel;
  lastBack = backLevel;

  handleRepeatButton(UP_PIN, upButton, true, now);
  handleRepeatButton(DOWN_PIN, downButton, false, now);

  // Other non-blocking project code can run here.
}
