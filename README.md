# TM1637 Menu Manager

Fast hierarchical menu navigation for Arduino and ESP32 projects using a 4-digit TM1637 display.

Version **2.0.2** keeps the lightweight v2 menu core and adds the v2.0.2 roadmap features: built-in non-blocking button handling, configurable button repeat, per-value wrapping, stop-before-wrap value behavior, and a non-blocking blinking dot indicator.

---

## Why v2?

The v1.x design works, but large menu trees become bulky because every `MenuObject` stores an Arduino `String`, navigation state is stored with wider `int` values, and the display is updated even when the shown text did not change.

v2 keeps the same readable object-based menu style, but makes the common path lighter and faster:

```cpp
MenuObject mainMenu("MAIN"),
           addressMenu("Addr"), addressSet("", 8),
           channelMenu("CHAn"), channelSet(""),
           displayMenu("dISP"), brightnessMenu("bRtn"), brightnessSet("");

MenuManager menuManager(&tm1637, &mainMenu);
```

---

## Main features

- Static hierarchical menu trees with `MenuObject` instances.
- Fast `nextItem()`, `previousItem()`, `enterMenu()`, and `exitMenu()` navigation.
- Optional built-in non-blocking `TM16xxButtons` handling.
- ENTER/BACK edge-triggering in the built-in button helper, so holding ENTER cannot enter/exit repeatedly.
- UP/DOWN hold-repeat support with configurable speed.
- Direct `jumpToMenu(MenuObject*)` support.
- Optional TM1637 dot indicator per item.
- Optional non-blocking blinking dot for status indicators such as DMX present.
- Numeric value binding for settings such as DMX address, brightness, speed, mode, and timeout values.
- Per-value wrap and stop-before-wrap behavior.
- Optional callbacks for enter, leave, and value changes.
- Display redraw cache to avoid repeatedly sending the same text to the TM1637.
- Optional display timeout and idle jump helpers.
- No dynamic allocation in normal static-menu use.

---

## Installation

### Arduino IDE

1. Copy this folder to your Arduino `libraries` folder.
2. Install dependency: **TM16xx LEDs and Buttons** by Maxint R&D.
3. Restart Arduino IDE.
4. Open one of the examples from `File > Examples > TM1637 Menu Manager`.

### PlatformIO

```ini
lib_deps =
  maxint-rd/TM16xx LEDs and Buttons
```

When using this library from GitHub:

```ini
lib_deps =
  https://github.com/ANLCRAW/TM1637_Menu_Manager.git
```

---

## Basic example

```cpp
#include <Arduino.h>
#include <TM1637.h>
#include <tm1637menuManager.h>
#include <tm1637menuObject.h>

TM1637 tm1637(26, 25); // CLK, DIO

MenuObject mainMenu("MAIN");
MenuObject addressMenu("Addr");
MenuObject addressSet("", 8);
MenuObject displayMenu("dISP");
MenuObject brightnessMenu("bRtn");
MenuObject brightnessSet("");

MenuManager menuManager(&tm1637, &mainMenu);

void setup() {
  tm1637.setupDisplay(true, 7);

  mainMenu.addSubMenu(&addressMenu);
    addressMenu.addSubMenu(&addressSet);

  mainMenu.addSubMenu(&displayMenu);
    displayMenu.addSubMenu(&brightnessMenu);
      brightnessMenu.addSubMenu(&brightnessSet);

  menuManager.showCurrentMenu();
}

void loop() {
  // Manual mode is still supported:
  // menuManager.enterMenu();
  // menuManager.exitMenu();
  // menuManager.nextItem();
  // menuManager.previousItem();
}
```

---

## v2.0.2 built-in non-blocking buttons

The library can now handle `TM16xxButtons` directly. This replaces manual `delay()` debounce code in simple menu projects.

```cpp
#include <TM16xxButtons.h>

#define ENTER 0x01
#define BACK  0x100
#define UP    0x02
#define DOWN  0x200

TM16xxButtons buttons(&tm1637);
MenuManager menu(&tm1637, &mainMenu);

void setup() {
  menu.configureButtonInput(&buttons, ENTER, BACK, UP, DOWN);
  menu.configureButtonRepeat(450, 120); // first repeat delay, repeat interval
  menu.showCurrentMenu();
}

void loop() {
  menu.tick();
  menu.updateButtonsNonBlocking();

  // Your LED, DMX, Art-Net, sACN, webserver, or sensor code keeps running.
}
```

Behavior:

| Button | Browse mode | Value-edit mode | Hold behavior |
| --- | --- | --- | --- |
| ENTER | Enter selected submenu | Exit value item | One-shot until released |
| BACK | Exit menu | Exit value item | One-shot until released |
| UP | Next item | Increase value | Repeats while held |
| DOWN | Previous item | Decrease value | Repeats while held |

This fixes the common problem where holding ENTER causes `enter -> exit -> enter -> exit`.

---

## v2.0.1 / v2.0.2 numeric value items

Use `bindValue()` when a menu item represents a numeric project setting. The library does not own the setting. It points to your variable, clamps it, formats it, and edits it.

```cpp
int32_t dmxAddress = 1;
int32_t brightness = 7;

MenuObject addressValue("");
MenuObject brightnessValue("");

void setupMenu() {
  addressValue.bindValue(&dmxAddress, 1, 512, 1, "A%03ld");
  brightnessValue.bindValue(&brightness, 0, 7, 1, "b%3ld");
}
```

Recommended 4-character formats:

| Setting | Example format | Example output |
| --- | --- | --- |
| DMX address | `"A%03ld"` | `A001` |
| Brightness | `"b%3ld"` | `b  7` |
| Speed | `"S%03ld"` | `S025` |
| Mode | `"n%3ld"` | `n  4` |
| Percent | `"%3ldP"` | `100P` |

---

## v2.0.2 value wrap and pause-before-wrap

`bindValue()` can configure value wrapping and pause-before-wrap in one line:

```cpp
void bindValue(int32_t* value,
               int32_t minValue,
               int32_t maxValue,
               int32_t step = 1,
               const char* format = "%4ld",
               bool valueWrap = true,
               bool pauseBeforeWrapAtMin = true,
               bool pauseBeforeWrapAtMax = true);
```

Examples:

```cpp
int32_t dmxAddress = 1;
int32_t mode = 0;
int32_t dimmer = 100;

MenuObject addressValue("");
MenuObject modeValue("");
MenuObject dimmerValue("");

void setup() {
  // Wrap enabled and pause enabled at both ends.
  // Hold UP: A512 stops. Release UP. Press UP again: A001.
  addressValue.bindValue(&dmxAddress, 1, 512, 1, "A%03ld", true, true, true);

  // Wrap enabled, but no pause.
  // 9 + UP immediately wraps to 0.
  modeValue.bindValue(&mode, 0, 9, 1, "n%3ld", true, false, false);

  // Wrap disabled. The value clamps between 0 and 100.
  dimmerValue.bindValue(&dimmer, 0, 100, 5, "d%03ld", false);
}
```

The older helpers still exist and can be used when you prefer separate commands:

```cpp
addressValue.bindValue(&dmxAddress, 1, 512, 1, "A%03ld", false);
addressValue.setValueWrap(true);
addressValue.configureValueStopBeforeWrap(true, true); // min, max
```

When using the built-in button helper, release detection is handled automatically. If you handle buttons manually, call `menu.clearCurrentValueWrapLock()` when the UP/DOWN button is released.

---

## v2.0.2 blinking dot

Use the blinking dot helper for indicators such as DMX present, Art-Net active, or warning state. It is non-blocking and runs from `tick()`.

Recommended pointer-driven style:

```cpp
bool dmxPresent = false;

void setup() {
  // The menu reads dmxPresent inside tick().
  // true  = blink every 500 ms
  // false = dot off
  // final true = keep blinking while the display is sleeping
  menu.configureBlinkingDot(0x01, 500, true, &dmxPresent, true);
}

void loop() {
  menu.tick();
  menu.updateButtonsNonBlocking();
}
```

Loop-driven style is also supported:

```cpp
void setup() {
  menu.configureBlinkingDot(0x01, 500, true);
}

void loop() {
  menu.setBlinkingDotEnabled(dmxPresent); // Safe to call every loop.
  menu.tick();
}
```

`setBlinkingDotEnabled()` only resets the blink timer when the enabled state changes, so calling it continuously will not freeze the blinking dot. The optional fifth `configureBlinkingDot()` argument is `blinkWhenSleep`; set it to `true` when the dot must keep blinking on a blank/sleeping display, for example `menu.configureBlinkingDot(0x01, 500, true, &dmxPresent, true);`. The dot value is passed to `TM1637::setDisplayToString()` as a mask. Use the mask that matches your display/library wiring.

---

## Callbacks

Callbacks are optional. They are useful when you want to save a value, refresh another part of your project, or print debug information.

```cpp
void onValueChange(MenuManager& manager, MenuObject* item, int32_t value) {
  Serial.print(item ? item->getName() : "value");
  Serial.print(" = ");
  Serial.println(value);
}

void setup() {
  menu.setOnValueChangeCallback(onValueChange);
}
```

---

## Idle and display timeout helpers

Call `tick()` from `loop()` to process idle features.

```cpp
void setup() {
  menu.configureDisplayTimeout(30000);                    // blank after 30 seconds
  menu.configureIdleJump(60000, MENU_IDLE_RESET_TO_ROOT);  // root after 60 seconds
}

void loop() {
  menu.tick();
  menu.updateButtonsNonBlocking();
}
```

---

## Examples

| Example | Shows |
| --- | --- |
| `simpleMenu` | Minimal manual menu tree. |
| `valueMenu` | Numeric values, callbacks, timeout, idle jump, non-blocking buttons. |
| `threeButtonMenu` | Three-button control layout. |
| `fourButtonMenu` | Four-button control layout. |
| `nonBlockingButtons` | Built-in `updateButtonsNonBlocking()` and repeat speed. |
| `valueWrap` | Per-value wrap behavior. |
| `stopBeforeWrap` | Stop at min/max until release before wrap. |
| `blinkingDot` | Non-blocking blinking dot status indicator. |

---

## API reference

### `MenuObject`

| Method | Description |
| --- | --- |
| `MenuObject(const char* name, uint8_t dot = 0)` | Create a menu item using a lightweight string-literal pointer. |
| `MenuObject(const String& name, uint8_t dot = 0)` | Compatibility constructor for dynamic names. |
| `bool addSubMenu(MenuObject* submenu)` | Add a submenu. |
| `bool setSubMenu(uint8_t index, MenuObject* submenu)` | Replace an existing submenu pointer. |
| `void clearSubMenus()` | Remove all submenu links. |
| `const char* getName() const` | Return the display label. |
| `String getNameString() const` | Return the label as an Arduino `String`. |
| `uint8_t getDot() const` | Return the dot mask/position value. |
| `MenuObject* getSubMenu(uint8_t index) const` | Return a child menu. |
| `uint8_t getSubMenuCount() const` | Return the number of children. |
| `bool hasSubMenus() const` | True when this item has children. |
| `void setName(...)` | Change the label. |
| `void setDot(uint8_t dot)` | Change the dot value. |
| `void bindValue(...)` | Bind a numeric project variable. Can also configure wrap and pause-before-wrap. |
| `void unbindValue()` | Remove the numeric value binding. |
| `bool isValueItem() const` | True when a value is bound. |
| `bool setValue(int32_t value)` | Set and clamp the bound value. |
| `bool incrementValue(uint8_t steps = 1)` | Increase the bound value. |
| `bool decrementValue(uint8_t steps = 1)` | Decrease the bound value. |
| `int32_t getValue() const` | Read the bound value, or `0` if no value is bound. |
| `void formatValue(char* buffer, size_t bufferSize) const` | Format the value for display. |
| `void setValueWrap(bool enabled)` | Enable/disable value wrap for this item. |
| `bool getValueWrap() const` | Read value-wrap state. |
| `void configureValueStopBeforeWrap(bool min, bool max)` | Require release before wrapping at min and/or max. |
| `void clearValueWrapLock()` | Notify the item that the edit button was released after stopping at an end. |

### `MenuManager`

| Method | Description |
| --- | --- |
| `bool enterMenu()` | Enter the selected submenu, or activate a selected value item. |
| `bool exitMenu()` | Go back one level, or reset the root selection to index 0. |
| `bool nextItem()` | Select the next item in the current menu. |
| `bool previousItem()` | Select the previous item in the current menu. |
| `bool jumpToMenu(MenuObject* target)` | Select any menu object inside the tree. |
| `void resetToRoot()` | Return to the root menu and select the first item. |
| `MenuObject* getCurrentMenu() const` | Get the currently selected visible menu item. |
| `bool incrementCurrentValue(uint8_t steps = 1)` | Increase the currently selected value item. |
| `bool decrementCurrentValue(uint8_t steps = 1)` | Decrease the currently selected value item. |
| `bool setCurrentValue(int32_t value)` | Set the currently selected value item. |
| `void clearCurrentValueWrapLock()` | Notify the selected value that UP/DOWN was released after stop-before-wrap. |
| `void setNavigationWrap(bool enabled)` | Enable or disable wrap-around navigation. |
| `void setCallbacks(...)` | Set enter, leave, and value-change callbacks. |
| `uint8_t getAccelerationSteps(...) const` | Convert long-press duration to edit steps. |
| `void configureButtonInput(...)` | Configure built-in `TM16xxButtons` handling. |
| `void setButtonInputEnabled(bool enabled)` | Enable/disable built-in button handling. |
| `void configureButtonRepeat(...)` | Configure UP/DOWN repeat timing. |
| `MenuButtonAction updateButtonsNonBlocking(...)` | Poll/process buttons without `delay()`. |
| `bool repeatHeldButton(...)` | Public repeat timing helper. |
| `void configureDisplayTimeout(...)` | Blank the display after idle time. |
| `void configureIdleJump(...)` | Return to root, jump to a menu, or blank after idle time. |
| `void tick(uint32_t nowMs = millis())` | Process timeout, idle behavior, and blinking dot. |
| `void configureBlinkingDot(...)` | Enable a non-blocking blinking dot, optionally linked to a live `bool` state pointer and optionally active while the display sleeps. |
| `void clearBlinkingDot()` | Disable blinking dot and clear it. |
| `void setBlinkingDotEnabled(bool enabled)` | Enable/disable blinking without changing settings. Safe to call every loop. |
| `bool isDisplaySleeping() const` | True when the timeout helper has blanked the display. |
| `void notifyActivity()` | Mark external activity and wake the display if needed. |
| `void showCurrentMenu(bool dmxDot = false)` | Show the selected visible menu item. |
| `void showText(const char* text, uint8_t dot = 0)` | Write custom text to the TM1637 display. |
| `void darkScreen(bool dmxDot = false)` | Blank the display. |
| `void forceRefresh()` | Force the next display write even if text/dot are cached. |

---

## Configuration macros

Define these before including the library, or as PlatformIO build flags.

| Macro | Default | Description |
| --- | ---: | --- |
| `TM1637_MENU_MAX_SUBMENUS` | `16` | Maximum child items per `MenuObject`. |
| `TM1637_MENU_MAX_DEPTH` | `8` | Maximum entered menu depth. |
| `TM1637_MENU_ENABLE_DISPLAY_CACHE` | `1` | Skip duplicate `setDisplayToString()` calls. Set to `0` to disable. |
| `TM1637_MENU_TEXT_CACHE_SIZE` | `12` | Number of bytes kept for redraw comparison and value formatting. |
| `TM1637_MENU_DEBUG` | `0` | Enable basic debug logging. |
| `TM1637_MENU_DEBUG_EXTRA` | `0` | Enable verbose debug logging. |

PlatformIO example:

```ini
build_flags =
  -DTM1637_MENU_MAX_SUBMENUS=20
  -DTM1637_MENU_MAX_DEPTH=10
```

---

## Migration notes

### v1.x to v2

- `MenuObject::getName()` now returns `const char*` instead of `String` to avoid heap use in the common path.
- Use `getNameString()` only when old code really needs an Arduino `String`.
- Navigation methods now return `bool`, so you can detect whether a movement actually happened. Existing code may ignore the return value.
- `jumpToMenu()` selects the target item in its parent, so the target label is what you see immediately.

Old code:

```cpp
Serial.println(menuManager.getCurrentMenu()->getName().c_str());
```

New code:

```cpp
Serial.println(menuManager.getCurrentMenu()->getName());
```

### v2.0.1 to v2.0.2

v2.0.2 is intended to be backwards compatible with v2.0.1.

- Existing manual button code still works.
- Built-in button handling is disabled until you call `configureButtonInput()`.
- Value wrap is disabled by default.
- Blinking dot is disabled until you call `configureBlinkingDot()`. Pass a `bool*` state pointer for automatic status-driven blinking. Use the optional `blinkWhenSleep` argument when the status dot should remain visible while the display is blanked by sleep/timeout.
- `tick()` should be called from `loop()` when using display timeout, idle jump, or blinking dot.

---

## Performance notes

- Prefer string literals: `MenuObject brightnessMenu("bRtn");`
- Avoid constructing menu labels in `loop()`.
- Use static/global `MenuObject` instances and build the tree once in `setup()`.
- Leave display caching enabled unless you intentionally need to force every write.
- Use `updateButtonsNonBlocking()` instead of `delay()` debounce when using `TM16xxButtons`.
- Use `bindValue()` for simple numeric settings instead of rebuilding text manually every loop.

---

## License

BSD-3-Clause. See `LICENSE`.
