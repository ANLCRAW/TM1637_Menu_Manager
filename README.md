# TM1637 Menu Manager

Fast hierarchical menu navigation for Arduino and ESP32 projects using a 4-digit TM1637 display.

Version **2.1.0** keeps the lightweight v2 core and adds the two v2.1.0 roadmap sections:

- **Display behavior**: scrolling labels, editable-value blinking, named dot/colon helpers, and non-blocking temporary messages.
- **Storage integration**: lightweight setting callbacks, settings synchronization examples, dirty flags, and save-on-leave workflows.

---

## Why v2?

The v1.x design works, but large menu trees become bulky because every `MenuObject` stores an Arduino `String`, navigation state is stored with wider values, and the display is updated even when the shown text did not change.

v2 keeps the same readable object-based menu style, but makes the common path lighter and faster:

```cpp
MenuObject mainMenu("MAIN"),
           addressMenu("Addr"), addressSet("", MENU_DOT_4),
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
- Numeric value binding for settings such as DMX address, brightness, speed, mode, and timeout values.
- Per-value wrap and pause-before-wrap behavior.
- Optional callbacks for enter, leave, and value changes.
- Display redraw cache to avoid repeatedly sending the same text to the TM1637.
- Optional display timeout, idle jump, and blinking dot helpers.
- v2.1.0 display helpers: scrolling text, editable-value blink, named dot masks, and temporary messages.
- v2.1.0 storage helpers: generic load/save callbacks, dirty flag, save-all-dirty, and load-all helpers.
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
MenuObject addressSet("", MENU_DOT_4);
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

## Built-in non-blocking buttons

The library can handle `TM16xxButtons` directly. This replaces manual `delay()` debounce code in simple menu projects.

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

---

## Numeric value items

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

## Value wrap and pause-before-wrap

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

Example:

```cpp
int32_t dmxAddress = 1;

MenuObject addressValue("");

void setup() {
  // Hold UP: A512 stops. Release UP. Press UP again: A001.
  addressValue.bindValue(&dmxAddress, 1, 512, 1, "A%03ld", true, true, true);
}
```

Older helpers are still available:

```cpp
addressValue.setValueWrap(true);
addressValue.configureValueStopBeforeWrap(true, true);
```

---

## v2.1.0 display behavior helpers

### Scrolling labels

Labels longer than four characters can scroll automatically without blocking `loop()`.

```cpp
MenuObject manufacturerMenu("ANLC-LED-CONTROLLER");

void setup() {
  menu.configureScrollingLabels(300, true); // intervalMs, enabled
}

void loop() {
  menu.tick(); // handles scroll timing
  menu.updateButtonsNonBlocking();
}
```

Example: `examples/scrollingLabels/ScrollingLabels.cpp`

### Editable-value blink

Blink the active value while editing, useful for showing that UP/DOWN will change the value.

```cpp
menu.configureEditableValueBlink(350, true);
```

Example: `examples/editableValueBlink/EditableValueBlink.cpp`

### Named dot helpers

Use readable names instead of raw masks:

```cpp
MenuObject dmxMenu("dMX ", MENU_DOT_DMX);
MenuObject statusMenu("STAT", MenuManager::dotFromPosition(4));

menu.configureBlinkingDot(MENU_DOT_DMX, 500, true, &dmxPresent, true);
```

Available names:

| Name | Meaning |
| --- | --- |
| `MENU_DOT_NONE` | no dot |
| `MENU_DOT_1` ... `MENU_DOT_4` | individual digit dots |
| `MENU_DOT_ALL` | all four dot bits |
| `MENU_DOT_DMX` | readable DMX-present alias for `MENU_DOT_1` |
| `MENU_DOT_RIGHT`, `MENU_DOT_CENTER`, `MENU_DOT_LEFT` | readable display-layout aliases |

Example: `examples/dotAbstraction/DotAbstraction.cpp`

### Temporary messages

Show short messages such as `SAVE`, `Err `, or `done` and automatically return to the active menu.

```cpp
menu.showTemporaryMessage("SAVE", 900, MENU_DOT_NONE, true);
```

The message is non-blocking. `menu.tick()` restores the menu when the time expires.

Example: `examples/temporaryMessage/TemporaryMessage.cpp`

---

## Blinking dot / DMX-present indicator

The blinking dot can be pointer-driven from a live project state:

```cpp
bool dmxPresent = false;

void setup() {
  menu.configureBlinkingDot(MENU_DOT_DMX, 500, true, &dmxPresent, true);
}

void loop() {
  menu.tick();
  menu.updateButtonsNonBlocking();

  // dmxPresent can be updated by your DMX receiver code.
}
```

Or loop-driven:

```cpp
menu.setBlinkingDotEnabled(dmxPresent); // safe to call every loop
```

When `blinkWhenSleep` is true, the dot can keep blinking while the display text is blanked by the display timeout.

---

## v2.1.0 storage integration

Storage has a built-in automatic backend and still supports custom callbacks. On ESP32, `configureUseStorage(true)` uses NVS through `Preferences`. On Arduino/AVR, it uses small EEPROM records. When enabled, the manager loads values on startup and silently saves dirty values when the user leaves a value item.

```cpp
int32_t dmxAddress = 1;
MenuObject addressValue("");

void setup() {
  addressValue.bindValue(&dmxAddress, 1, 512, 1, "A%03ld", true, true, true);

  setupMenuStructure();

  // Load all value items now. Later, when the user edits a value and leaves
  // the value item, the library saves it automatically and silently.
  menu.configureUseStorage(true);

  // Optional. Without this line the save is still automatic, but no message is shown.
  menu.configureShowTemporaryMessageOnSave("SAVE", 700);
}
```


Custom storage callbacks are still supported. If a value item has `bindStorage()`, the manager uses that callback instead of the built-in NVS/EEPROM backend.

```cpp
addressValue.bindStorage("dmx", loadSetting, saveSetting, true);
```

### Dirty flag

Changing a bound value marks it dirty:

```cpp
if (addressValue.isValueDirty()) {
  addressValue.saveValueToStorage(); // clears dirty by default
}
```

Manager helpers are also available:

```cpp
menu.saveCurrentValueToStorage();
menu.loadCurrentValueFromStorage();
menu.saveAllDirtyValues();
menu.saveAllValuesToStorage();
menu.loadAllValuesFromStorage();
```

Examples:

| Example | What it shows |
| --- | --- |
| `examples/storageBinding/StorageBinding.cpp` | generic storage callback binding |
| `examples/settingsSync/SettingsSync.cpp` | sync menu values with a project settings struct |
| `examples/dirtyFlag/DirtyFlag.cpp` | dirty flag / save-on-change workflow |
| `examples/saveOnLeave/SaveOnLeave.cpp` | save only when leaving a value menu |
| `examples/automaticStorage/AutomaticStorage.cpp` | built-in ESP32 NVS / Arduino EEPROM automatic storage |

---

## Useful API summary

```cpp
// Navigation
menu.enterMenu();
menu.exitMenu();
menu.nextItem();
menu.previousItem();
menu.jumpToMenu(&someMenu);
menu.resetToRoot();

// Values
value.bindValue(&setting, minValue, maxValue, step, "A%03ld", true, true, true);
menu.incrementCurrentValue();
menu.decrementCurrentValue();
menu.setCurrentValue(123);

// Buttons
menu.configureButtonInput(&buttons, ENTER, BACK, UP, DOWN);
menu.configureButtonRepeat(450, 120);
menu.updateButtonsNonBlocking();

// Display behavior
menu.configureScrollingLabels(300, true);
menu.configureEditableValueBlink(350, true);
menu.configureBlinkingDot(MENU_DOT_DMX, 500, true, &dmxPresent, true);
menu.showTemporaryMessage("SAVE", 900);
menu.configureDisplayTimeout(15000, false);
menu.tick();

// Storage
menu.configureUseStorage(true); // ESP32 NVS, Arduino/AVR EEPROM
menu.configureShowTemporaryMessageOnSave("SAVE", 700); // optional
value.bindStorage("dmx", loadSetting, saveSetting, true); // optional custom override
value.isValueDirty();
value.saveValueToStorage();
menu.saveAllDirtyValues();
```

---

## Migration notes

### v2.0.2 to v2.1.0

v2.1.0 is intended to be backwards compatible with v2.0.2 sketches.

New optional helpers were added. Existing code does not need to change unless you want the new scrolling, blinking, temporary-message, dot-name, or storage features.

### v1.x to v2.x

- Prefer `const char*` labels: `MenuObject item("Addr");`
- `String` labels still work through the compatibility constructor, but static labels are faster and smaller.
- Navigation methods now return `bool` so sketches can know whether something changed.
- Use `forceRefresh()` if external display code writes to the TM1637 and the menu must redraw afterwards.
- Use `configureButtonInput()` for simple non-blocking button projects, or keep your own button system and call `enterMenu()`, `exitMenu()`, `nextItem()`, and `previousItem()` manually.

---

## Roadmap

See `ROADMAP.md` for completed v2.0.1, v2.0.2, v2.1.0 work and possible v2.2.0 cleanup ideas.
