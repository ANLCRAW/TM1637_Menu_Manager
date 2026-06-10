# TM1637 Menu Manager

Fast hierarchical menu navigation for Arduino and ESP32 projects using a 4-digit TM1637 display.

Version **2.0.1** builds on the v2 performance rewrite and adds the usability helpers that were planned in the roadmap: callbacks, numeric value items, optional wrap/no-wrap navigation, long-press acceleration support, display timeout support, idle jump support, and extra examples.

---

## Why v2?

The v1.x design works, but large menu trees become bulky because every `MenuObject` stores an Arduino `String`, navigation state is stored with wider `int` values, and the display is updated even when the shown text did not change.

v2 keeps the same readable object-based menu style, but makes the common path lighter and faster:

```cpp
MenuObject mainMenu("MAIN"),
           addressMenu("Addr"), addressSet("", 8),
           channelMenu("CHAn"), channelSet(""),
           staticMenu("STAT"), staticSet("", 4),
           displayMenu("dISP"), brightnessMenu("bRtn"), brightnessSet("");

MenuManager menuManager(&tm1637, &mainMenu);
```

---

## Main features

- Hierarchical menu trees with static `MenuObject` instances.
- Fast `nextItem()`, `previousItem()`, `enterMenu()`, and `exitMenu()` navigation.
- Direct `jumpToMenu(MenuObject*)` support.
- Optional TM1637 dot indicator per item.
- No ownership surprises: the manager does **not** allocate or delete your menus.
- Null-safe and bounds-checked submenu access.
- Display redraw cache to avoid repeatedly sending the same text to the TM1637.
- Configurable maximum submenu count and navigation depth.
- Backwards-friendly construction from string literals and `String` values.
- v2.0.1 numeric value items for settings such as DMX address, dimmer, speed, mode, brightness, and timeout.
- v2.0.1 callbacks for enter, leave, and value changes.
- v2.0.1 idle helpers for display timeout and automatic return-to-root / jump-to-menu behavior.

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
  // Connect these calls to your button handler:
  // menuManager.enterMenu();
  // menuManager.exitMenu();
  // menuManager.nextItem();
  // menuManager.previousItem();
}
```

---

## Button navigation example

```cpp
void navigateMenu(uint32_t buttonPress) {
  if (buttonPress == ENTER) {
    menuManager.enterMenu();
  } else if (buttonPress == BACK) {
    menuManager.exitMenu();
  } else if (buttonPress == UP) {
    menuManager.nextItem();
  } else if (buttonPress == DOWN) {
    menuManager.previousItem();
  }
}
```

---

## v2.0.1 numeric value items

Use `bindValue()` when a menu item represents a numeric project setting. The library does not own the setting. It only points to your variable, clamps it, formats it, and edits it.

```cpp
int32_t dmxAddress = 1;
int32_t brightness = 7;

MenuObject mainMenu("MAIN");
MenuObject addressMenu("Addr");
MenuObject addressValue("");
MenuObject brightnessMenu("bRtn");
MenuObject brightnessValue("");

MenuManager menu(&tm1637, &mainMenu);

void setupMenu() {
  addressValue.bindValue(&dmxAddress, 1, 512, 1, "A%03ld");
  brightnessValue.bindValue(&brightness, 0, 7, 1, "b%3ld");

  mainMenu.addSubMenu(&addressMenu);
    addressMenu.addSubMenu(&addressValue);

  mainMenu.addSubMenu(&brightnessMenu);
    brightnessMenu.addSubMenu(&brightnessValue);
}

void handleButtons(uint32_t button) {
  if (menu.getCurrentMenu()->isValueItem()) {
    if (button == UP) menu.incrementCurrentValue();
    if (button == DOWN) menu.decrementCurrentValue();
    if (button == ENTER) menu.exitMenu();
    return;
  }

  if (button == ENTER) menu.enterMenu();
  if (button == BACK)  menu.exitMenu();
  if (button == UP)    menu.nextItem();
  if (button == DOWN)  menu.previousItem();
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

## v2.0.1 callbacks

Callbacks are optional. They are useful when you want to save a value, refresh another part of your project, or print debug information.

```cpp
void onEnter(MenuManager& manager, MenuObject* item) {
  Serial.print("Enter: ");
  Serial.println(item ? item->getName() : "NULL");
}

void onLeave(MenuManager& manager, MenuObject* item) {
  Serial.print("Leave: ");
  Serial.println(item ? item->getName() : "NULL");
}

void onValueChange(MenuManager& manager, MenuObject* item, int32_t value) {
  Serial.print("Value changed: ");
  Serial.print(item ? item->getName() : "value");
  Serial.print(" = ");
  Serial.println(value);
}

void setup() {
  menu.setCallbacks(onEnter, onLeave, onValueChange);
}
```

---

## v2.0.1 wrap/no-wrap navigation

By default, navigation wraps around. That means pressing `nextItem()` on the last item goes back to the first item.

Disable wrap when you want hard ends:

```cpp
menu.setNavigationWrap(false);
```

Re-enable wrap:

```cpp
menu.setNavigationWrap(true);
```

---

## v2.0.1 long-press acceleration

The library stays independent from button libraries, so it does not detect long presses by itself. Your button handler can pass the hold time to `getAccelerationSteps()` and then use that result for faster value editing.

```cpp
uint32_t heldMs = millis() - buttonHoldStart;
uint8_t steps = menu.getAccelerationSteps(heldMs);

if (holdingUp) {
  menu.incrementCurrentValue(steps);
}

if (holdingDown) {
  menu.decrementCurrentValue(steps);
}
```

Default behavior:

- First 500 ms: 1 step.
- After that: one extra step every 150 ms.
- Maximum: 10 steps per call.

You can tune it:

```cpp
uint8_t steps = menu.getAccelerationSteps(heldMs, 700, 100, 20);
```

---

## v2.0.1 display timeout and idle jump

Call `menu.tick()` from `loop()` to enable idle behavior.

Blank the display after 30 seconds without button activity:

```cpp
menu.configureDisplayTimeout(30000);

void loop() {
  menu.tick();
}
```

Blank the display and return to root when the next button wakes it:

```cpp
menu.configureDisplayTimeout(30000, true);
```

Automatically return to root after 60 seconds without button activity:

```cpp
menu.configureIdleJump(60000, MENU_IDLE_RESET_TO_ROOT);
```

Automatically jump to a specific menu item after 60 seconds:

```cpp
menu.configureIdleJump(60000, MENU_IDLE_JUMP_TO_MENU, &infoMenu);
```

Important: timeout and idle behavior only run when your sketch calls `menu.tick()` regularly.

---

## API reference

### `MenuObject`

| Method | Description |
| --- | --- |
| `MenuObject(const char* name, uint8_t dot = 0)` | Create a menu item using a lightweight string-literal pointer. Best for static menus. |
| `MenuObject(const String& name, uint8_t dot = 0)` | Compatibility constructor for dynamic names. Copies the string internally. |
| `bool addSubMenu(MenuObject* submenu)` | Add a submenu. Returns `false` if full or invalid. |
| `bool setSubMenu(uint8_t index, MenuObject* submenu)` | Replace an existing submenu pointer. |
| `void clearSubMenus()` | Remove all submenu links from the object. |
| `const char* getName() const` | Return the display label. |
| `String getNameString() const` | Return the label as an Arduino `String` when old code needs it. |
| `uint8_t getDot() const` | Return the dot mask/position value. |
| `MenuObject* getSubMenu(uint8_t index) const` | Return a child menu by index. |
| `uint8_t getSubMenuCount() const` | Return the number of children. |
| `bool hasSubMenus() const` | True when this item has children. |
| `void setName(...)` | Change the label. |
| `void setDot(uint8_t dot)` | Change the dot value. |
| `void bindValue(...)` | Bind a numeric project variable to the menu item. |
| `void unbindValue()` | Remove the numeric value binding. |
| `bool isValueItem() const` | True when a value is bound. |
| `bool setValue(int32_t value)` | Set and clamp the bound value. |
| `bool incrementValue(uint8_t steps = 1)` | Increase the bound value. |
| `bool decrementValue(uint8_t steps = 1)` | Decrease the bound value. |
| `int32_t getValue() const` | Read the bound value, or `0` if no value is bound. |
| `void formatValue(char* buffer, size_t bufferSize) const` | Format the value for display. |

### `MenuManager`

| Method | Description |
| --- | --- |
| `bool enterMenu()` | Enter the selected submenu, or activate a selected value item. |
| `bool exitMenu()` | Go back one level, or reset the root selection to index 0. |
| `bool nextItem()` | Select the next item in the current menu. |
| `bool previousItem()` | Select the previous item in the current menu. |
| `bool jumpToMenu(MenuObject* target)` | Select any menu object inside the tree. |
| `void resetToRoot()` | Return to the root menu and select the first item. |
| `MenuObject* getRootMenu() const` | Get the root menu. |
| `MenuObject* getCurrentMenu() const` | Get the currently selected visible menu item. |
| `MenuObject* getCurrentContainer() const` | Get the menu level currently being browsed. |
| `uint8_t getCurrentIndex() const` | Get the selected index in the current container. |
| `uint8_t getDepth() const` | Get the current navigation depth. |
| `bool incrementCurrentValue(uint8_t steps = 1)` | Increase the currently selected value item. |
| `bool decrementCurrentValue(uint8_t steps = 1)` | Decrease the currently selected value item. |
| `bool setCurrentValue(int32_t value)` | Set the currently selected value item. |
| `bool showCurrentValue()` | Force-display the current value item. |
| `void setNavigationWrap(bool enabled)` | Enable or disable wrap-around navigation. |
| `bool getNavigationWrap() const` | Read the wrap-around setting. |
| `void setCallbacks(...)` | Set enter, leave, and value-change callbacks. |
| `uint8_t getAccelerationSteps(...) const` | Convert long-press duration to edit steps. |
| `void configureDisplayTimeout(uint32_t timeoutMs, bool wakeToRoot = false)` | Blank the display after idle time. |
| `void configureIdleJump(uint32_t idleMs, MenuIdleAction action, MenuObject* target = nullptr)` | Return to root, jump to a menu, or blank after idle time. |
| `void tick(uint32_t nowMs = millis())` | Process timeout and idle behavior. Call from `loop()`. |
| `bool isDisplaySleeping() const` | True when the timeout helper has blanked the display. |
| `void notifyActivity()` | Mark external activity and wake the display if needed. |
| `void showCurrentMenu(bool dmxDot = false)` | Show the selected visible menu item. |
| `void showCurrentScriptMenu(bool dmxDot = false)` | Show the current container label. |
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

## v1.x to v2 migration notes

Most menu declarations keep working:

```cpp
MenuObject mainMenu("MAIN");
MenuObject valueMenu("", 4);
```

Important changes from v1.x:

- `MenuObject::getName()` now returns `const char*` instead of `String` to avoid heap use in the common path.
- Use `getNameString()` only when old code really needs an Arduino `String`.
- Navigation methods now return `bool`, so you can detect whether a movement actually happened. Existing code may ignore the return value.
- Debug macros are now configured with `TM1637_MENU_DEBUG` and `TM1637_MENU_DEBUG_EXTRA` instead of editing the library source.
- `jumpToMenu()` selects the target item in its parent, so the target label is what you see immediately.

Old code:

```cpp
Serial.println(menuManager.getCurrentMenu()->getName().c_str());
```

New code:

```cpp
Serial.println(menuManager.getCurrentMenu()->getName());
```

---

## v2.0.0 to v2.0.1 migration notes

v2.0.1 is intended to be backwards compatible with v2.0.0.

- Existing menu trees keep working.
- Existing manual value-edit screens keep working.
- Wrap-around navigation is still enabled by default.
- New idle behavior is disabled until you call `configureDisplayTimeout()` or `configureIdleJump()` and call `tick()` from `loop()`.
- Value items are only active after calling `bindValue()` on a `MenuObject`.

---

## Performance notes

For best performance and lowest RAM usage:

- Prefer string literals: `MenuObject brightnessMenu("bRtn");`
- Avoid constructing menu labels in `loop()`.
- Use static/global `MenuObject` instances and build the tree once in `setup()`.
- Leave display caching enabled unless you intentionally need to force every write.
- Call `forceRefresh()` after changing brightness, flipping the display, or reinitializing the TM1637 driver.
- Use `bindValue()` for simple numeric settings instead of rebuilding text manually every loop.

---

## License

BSD-3-Clause. See `LICENSE`.
