# TM1637 Menu Manager

Fast hierarchical menu navigation for Arduino and ESP32 projects using a 4-digit TM1637 display.

Version **2.0.0** is a performance-focused rewrite of the original library. It keeps the simple object-based menu style, but removes the slow/bulky `String`-based hot path, improves bounds checking, adds redraw caching, and makes direct menu jumps safer.

---

## Why v2.0.0?

The v1.x design works, but large menu trees become bulky because every `MenuObject` stores an Arduino `String`, navigation state is stored with wider `int` values, and the display is updated even when the shown text did not change.

v2.0.0 is optimized for embedded menu trees like this:

```cpp
MenuObject mainMenu("MAIN"),
           addressMenu("Addr"), changeAddressMenu("", 8),
           channelMenu("CHAn"), channelSet(""),
           staticMenu("STAT"), staticSet("", 4),
           displayMenu("dISP"), brightnessMenu("bRtn"), changeBrightnessMenu("");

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

### `MenuManager`

| Method | Description |
| --- | --- |
| `bool enterMenu()` | Enter the selected submenu when it has children. |
| `bool exitMenu()` | Go back one level, or reset the root selection to index 0. |
| `bool nextItem()` | Select the next item in the current menu. |
| `bool previousItem()` | Select the previous item in the current menu. |
| `bool jumpToMenu(MenuObject* target)` | Select any menu object inside the tree. |
| `void resetToRoot()` | Return to the root menu and select the first item. |
| `MenuObject* getCurrentMenu() const` | Get the currently selected visible menu item. |
| `MenuObject* getCurrentContainer() const` | Get the menu level currently being browsed. |
| `uint8_t getCurrentIndex() const` | Get the selected index in the current container. |
| `uint8_t getDepth() const` | Get the current navigation depth. |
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
| `TM1637_MENU_TEXT_CACHE_SIZE` | `12` | Number of bytes kept for redraw comparison. |
| `TM1637_MENU_DEBUG` | `0` | Enable basic debug logging. |
| `TM1637_MENU_DEBUG_EXTRA` | `0` | Enable verbose debug logging. |

PlatformIO example:

```ini
build_flags =
  -DTM1637_MENU_MAX_SUBMENUS=20
  -DTM1637_MENU_MAX_DEPTH=10
```

---

## v1.x to v2.0.0 migration notes

Most menu declarations keep working:

```cpp
MenuObject mainMenu("MAIN");
MenuObject valueMenu("", 4);
```

Important changes:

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

## Performance notes

For best performance and lowest RAM usage:

- Prefer string literals: `MenuObject brightnessMenu("bRtn");`
- Avoid constructing menu labels in `loop()`.
- Use static/global `MenuObject` instances and build the tree once in `setup()`.
- Leave display caching enabled unless you intentionally need to force every write.
- Call `forceRefresh()` after changing brightness, flipping the display, or reinitializing the TM1637 driver.

---

## License

BSD-3-Clause. See `LICENSE`.
