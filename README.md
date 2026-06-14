# TM1637 Menu Manager

Fast hierarchical menu navigation for Arduino and ESP32 projects using a 4-digit TM1637 display.

Version **2.1.2** keeps the lightweight v2 core, completes the README/API coverage, improves automatic storage safety, and adds stable TM16xx button debouncing.

---

## Why v2?

The v1.x design works, but large menu trees become bulky because every `MenuObject` stores an Arduino `String`, navigation state is stored with wider values, and the display is updated even when the shown text did not change.

v2 keeps the same readable object-based menu style, but makes the common path lighter and faster:

```cpp
MenuObject mainMenu("MAIN"),
           addressMenu("Addr"), addressValue("", MENU_DOT_4),
           channelMenu("CHAn"), channelValue(""),
           displayMenu("dISP"), brightnessMenu("bRtn"), brightnessValue("");

MenuManager menu(&tm1637, &mainMenu);
```

---

## Main features

- Static hierarchical menu trees with `MenuObject` instances.
- Fast `nextItem()`, `previousItem()`, `enterMenu()`, and `exitMenu()` navigation.
- Optional built-in non-blocking `TM16xxButtons` handling.
- ENTER/BACK edge-triggering in the built-in button helper, so holding ENTER cannot enter/exit repeatedly.
- Stable button debounce with optional multi-key rejection, so a noisy scan cannot turn one key into another.
- UP/DOWN hold-repeat support with configurable speed and acceleration.
- Numeric value binding for settings such as DMX address, brightness, speed, mode, and timeout values.
- Per-value wrap and pause-before-wrap behavior.
- Optional callbacks for enter, leave, and value changes.
- Display redraw cache to avoid repeatedly sending the same text to the TM1637.
- Optional display timeout, idle jump, scrolling labels, editable-value blink, temporary messages, and blinking dots.
- Automatic storage: ESP32 NVS/Preferences or Arduino/AVR EEPROM records.
- Storage skips physical writes when the stored value is already the same.
- EEPROM writes are limited to a configured menu storage area, and ESP32 NVS uses a configurable namespace.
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
MenuObject addressValue("", MENU_DOT_4);
MenuObject displayMenu("dISP");
MenuObject brightnessMenu("bRtn");
MenuObject brightnessValue("");

MenuManager menu(&tm1637, &mainMenu);

int32_t dmxAddress = 1;
int32_t brightness = 7;

void setup() {
  tm1637.setupDisplay(true, 7);

  addressValue.bindValue(&dmxAddress, 1, 512, 1, "A%03ld", true, true, true);
  brightnessValue.bindValue(&brightness, 0, 7, 1, "b%3ld");

  mainMenu.addSubMenu(&addressMenu);
    addressMenu.addSubMenu(&addressValue);

  mainMenu.addSubMenu(&displayMenu);
    displayMenu.addSubMenu(&brightnessMenu);
      brightnessMenu.addSubMenu(&brightnessValue);

  menu.showCurrentMenu();
}

void loop() {
  menu.tick();
  // Manual mode is still supported:
  // menu.enterMenu();
  // menu.exitMenu();
  // menu.nextItem();
  // menu.previousItem();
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
MenuObject addressValue("");

void setupMenu() {
  addressValue.bindValue(&dmxAddress, 1, 512, 1, "A%03ld", true, true, true);
}
```

Read the live value directly from your variable or from the object:

```cpp
Serial.println(dmxAddress);
Serial.println(addressValue.getValue());

int32_t minAddress = addressValue.getMinValue();
int32_t maxAddress = addressValue.getMaxValue();
int32_t stepSize   = addressValue.getStep();
```

Useful value commands:

```cpp
addressValue.setValue(100);
addressValue.incrementValue();
addressValue.decrementValue();
addressValue.formatValue(buffer, sizeof(buffer));
addressValue.setValueFormat("A%03ld");
addressValue.unbindValue();

menu.setCurrentValue(123);
menu.incrementCurrentValue();
menu.decrementCurrentValue();
menu.showCurrentValue();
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
// Hold UP: A512 stops. Release UP. Press UP again: A001.
addressValue.bindValue(&dmxAddress, 1, 512, 1, "A%03ld", true, true, true);
```

Older helpers are still available:

```cpp
addressValue.setValueWrap(true);
addressValue.configureValueStopBeforeWrap(true, true);
addressValue.clearValueWrapLock();
```

---

## Long-press acceleration

For custom button code, use `getAccelerationSteps()` to increase/decrease values faster the longer the button is held.

```cpp
uint32_t heldMs = millis() - upPressedAt;
uint8_t steps = menu.getAccelerationSteps(heldMs, 500, 150, 10);
menu.incrementCurrentValue(steps);
```

Example: `examples/getAccelerationSteps/GetAccelerationSteps.cpp`

---

## Display behavior helpers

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
menu.setEditableValueBlinkEnabled(true);
bool enabled = menu.getEditableValueBlinkEnabled();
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
menu.clearTemporaryMessage();
```

The message is non-blocking. `menu.tick()` restores the menu when the time expires.

Example: `examples/temporaryMessage/TemporaryMessage.cpp`

### Display timeout

Blank the display after a period without menu activity.

```cpp
menu.configureDisplayTimeout(15000, false); // timeoutMs, wakeToRoot

void loop() {
  menu.tick();
  menu.updateButtonsNonBlocking();
}
```

Commands:

```cpp
menu.configureDisplayTimeout(15000, true);
menu.clearDisplayTimeout();
bool sleeping = menu.isDisplaySleeping();
menu.notifyActivity();
```

### Idle jump

`configureIdleJump()` can automatically reset the menu, jump to a status/info page, or darken the screen after no activity.

```cpp
// Return to MAIN after 10 seconds of no menu/button activity.
menu.configureIdleJump(10000, MENU_IDLE_RESET_TO_ROOT);

// Or jump to a specific status menu.
menu.configureIdleJump(10000, MENU_IDLE_JUMP_TO_MENU, &infoMenu);

// Or blank the display.
menu.configureIdleJump(10000, MENU_IDLE_DARK_SCREEN);
```

`menu.tick()` must run in `loop()` for the idle timer to work. Button actions call `notifyActivity()` internally. For external events, call `menu.notifyActivity()` yourself.

```cpp
void loop() {
  menu.tick();
  menu.updateButtonsNonBlocking();

  if (externalWakeEvent) {
    menu.notifyActivity();
  }
}
```

Example: `examples/idleJump/IdleJump.cpp`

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

Commands:

```cpp
menu.configureBlinkingDot(MENU_DOT_DMX, 500, true, &dmxPresent, true);
menu.setBlinkingDotEnabled(true);
menu.getBlinkingDotEnabled();
menu.getBlinkingDotState();
menu.clearBlinkingDot();
```

When `blinkWhenSleep` is true, the dot can keep blinking while the display text is blanked by the display timeout.

---

## Automatic storage

Storage has a built-in automatic backend and still supports custom callbacks.

- ESP32: `Preferences` / NVS using a configurable namespace.
- Arduino / AVR: EEPROM records inside a configured bounded EEPROM area.
- Values are loaded when `configureUseStorage(true)` is called.
- Dirty values are saved automatically when the user leaves a value item.
- Saving is silent by default.
- v2.1.1 skips the physical write when the stored value is already the same, extending flash/EEPROM lifetime.

```cpp
int32_t dmxAddress = 1;
MenuObject addressValue("");

void setup() {
  addressValue.bindValue(&dmxAddress, 1, 512, 1, "A%03ld", true, true, true);

  setupMenuStructure();

  // ESP32: namespace "tm1637menu".
  // Arduino/AVR: EEPROM area starts at TM1637_MENU_EEPROM_OFFSET and uses
  // TM1637_MENU_EEPROM_SIZE bytes.
  menu.configureUseStorage(true);

  // Optional. Without this line the save is automatic, but no message is shown.
  menu.configureShowTemporaryMessageOnSave("SAVE", 700);

  // dmxAddress and addressValue.getValue() now contain the restored value.
}
```

### Protect other NVS / EEPROM users

ESP32 NVS is isolated by namespace. Use a project-specific namespace when several libraries or sketches use NVS:

```cpp
menu.configureUseStorage(true, "myFixtureMenu");
```

Arduino EEPROM has no global allocator, so the library writes only inside the EEPROM window you configure. Reserve a range that your own sketch and other libraries do not use:

```cpp
// Use only EEPROM bytes 128..383 for menu records.
menu.configureUseStorage(true, "myFixtureMenu", true, 128, 256);

// Same result in two steps:
menu.configureStorageArea(128, 256);
menu.configureUseStorage(true, "myFixtureMenu");
```

The EEPROM records also include a namespace hash, so two menu managers can share the same reserved window without reading each other's records when they use different namespaces. They still share the capacity of that reserved window.

### Show SAVE only when wanted

```cpp
menu.configureShowTemporaryMessageOnSave("SAVE", 700);
menu.clearShowTemporaryMessageOnSave();
```

No `SAVE` message is shown unless `configureShowTemporaryMessageOnSave()` is called.

### Custom storage callbacks

If a value item has `bindStorage()`, the manager uses that callback instead of the built-in NVS/EEPROM backend.

```cpp
addressValue.bindStorage("dmx", loadSetting, saveSetting, true);
```

`saveValueToStorage()` also skips the write when a load callback is available and the already-stored value equals the current value.

### Dirty flag

Changing a bound value marks it dirty:

```cpp
if (addressValue.isValueDirty()) {
  addressValue.saveValueToStorage(); // clears dirty by default
}
```

Manager helpers:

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

## API reference

### `MenuManager`

#### Navigation and state

```cpp
menu.getRootMenu();
menu.getCurrentContainer();
menu.getCurrentMenu();
menu.getCurrentIndex();
menu.getDepth();

menu.enterMenu();
menu.exitMenu();
menu.nextItem();
menu.previousItem();
menu.jumpToMenu(&someMenu);
menu.resetToRoot();

menu.getCurrentMenuIsMain();
menu.getTargetMenuIsMain(&someMenu);
menu.getCurrentMenuIsSub();
menu.getCurrentMenuIsSubSub();
```

#### Current value helpers

```cpp
menu.incrementCurrentValue();
menu.decrementCurrentValue();
menu.setCurrentValue(123);
menu.showCurrentValue();
menu.clearCurrentValueWrapLock();
```

#### Navigation behavior and callbacks

```cpp
menu.setNavigationWrap(true);
menu.getNavigationWrap();

menu.setCallbacks(onEnter, onLeave, onValueChange);
menu.setOnEnterCallback(onEnter);
menu.setOnLeaveCallback(onLeave);
menu.setOnValueChangeCallback(onValueChange);
```

#### Buttons and acceleration

```cpp
menu.configureButtonInput(&buttons, ENTER, BACK, UP, DOWN);
menu.setButtonInputEnabled(true);
menu.getButtonInputEnabled();
menu.configureButtonRepeat(450, 120);
menu.configureButtonDebounce(35, true);
menu.updateButtonsNonBlocking();
menu.updateButtonsNonBlocking(pressedMask, millis());
menu.repeatHeldButton(MENU_BUTTON_UP, isHeld, millis());
menu.getAccelerationSteps(heldMs, 500, 150, 10);
```

#### Display behavior

```cpp
menu.configureScrollingLabels(300, true);
menu.setScrollingLabelsEnabled(true);
menu.getScrollingLabelsEnabled();

menu.configureEditableValueBlink(350, true);
menu.setEditableValueBlinkEnabled(true);
menu.getEditableValueBlinkEnabled();

MenuManager::dotFromPosition(1);
MenuManager::dots(MENU_DOT_DMX);

menu.showTemporaryMessage("SAVE", 700, MENU_DOT_NONE, true);
menu.clearTemporaryMessage();

menu.configureDisplayTimeout(15000, false);
menu.clearDisplayTimeout();
menu.configureIdleJump(10000, MENU_IDLE_RESET_TO_ROOT);
menu.configureIdleJump(10000, MENU_IDLE_JUMP_TO_MENU, &infoMenu);
menu.clearIdleJump();
menu.tick();

menu.configureBlinkingDot(MENU_DOT_DMX, 500, true, &dmxPresent, true);
menu.clearBlinkingDot();
menu.setBlinkingDotEnabled(true);
menu.getBlinkingDotEnabled();
menu.getBlinkingDotState();
menu.isDisplaySleeping();
menu.notifyActivity();
```

#### Display output

```cpp
menu.showCurrentMenu();
menu.showCurrentScriptMenu();
menu.darkScreen();
menu.showText("done", MENU_DOT_NONE);
menu.forceRefresh();
```

#### Button debounce

For TM1637 keypads, enable stable-mask filtering when a press sometimes appears as a neighbouring key. The feature is opt-in so existing sketches keep the old immediate behavior until this function is called:

```cpp
menu.configureButtonDebounce(35, true);
```

`debounceMs` is the time a non-zero key mask must remain unchanged before the menu accepts it. `rejectMultiKey=true` ignores ambiguous scans with more than one key bit set. Use `configureButtonDebounce(0, false)` only when you need the old immediate behavior.

#### Storage

```cpp
menu.configureUseStorage(true);
menu.configureUseStorage(true, "myFixtureMenu", true, 128, 256);
menu.configureStorageArea(128, 256);
menu.getUseStorage();

menu.configureShowTemporaryMessageOnSave("SAVE", 700);
menu.clearShowTemporaryMessageOnSave();

menu.saveCurrentValueToStorage();
menu.loadCurrentValueFromStorage();
menu.saveAllDirtyValues();
menu.saveAllValuesToStorage();
menu.loadAllValuesFromStorage();
```

### `MenuObject`

#### Tree and label helpers

```cpp
item.addSubMenu(&child);
item.setSubMenu(0, &child);
item.clearSubMenus();

item.getName();
item.getNameString();
item.setName("Addr");
item.getDot();
item.setDot(MENU_DOT_DMX);

item.getSubMenu(0);
item.getSubMenuCount();
item.hasSubMenus();
```

#### Value helpers

```cpp
value.bindValue(&setting, minValue, maxValue, step, "A%03ld", true, true, true);
value.unbindValue();
value.isValueItem();

value.setValue(123);
value.incrementValue();
value.decrementValue();
value.getValue();
value.getMinValue();
value.getMaxValue();
value.getStep();

value.getValueFormat();
value.setValueFormat("A%03ld");
value.formatValue(buffer, sizeof(buffer));

value.setValueWrap(true);
value.getValueWrap();
value.configureValueStopBeforeWrap(true, true);
value.getStopAtMinBeforeWrap();
value.getStopAtMaxBeforeWrap();
value.clearValueWrapLock();
```

#### Storage and dirty flag

```cpp
value.bindStorage("dmx", loadSetting, saveSetting, true);
value.unbindStorage();
value.loadValueFromStorage();
value.saveValueToStorage();
value.getStorageKey();
value.hasStorageBinding();

value.isValueDirty();
value.setValueDirty(true);
value.markValueClean();
```

---

## Examples

| Example | What it shows |
| --- | --- |
| `examples/simpleMenu/Example.cpp` | simple manual menu |
| `examples/simpleMenu/Example_buttons.cpp` | basic button navigation |
| `examples/valueMenu/ValueMenu.cpp` | numeric value editing |
| `examples/getAccelerationSteps/GetAccelerationSteps.cpp` | long-press acceleration |
| `examples/nonBlockingButtons/NonBlockingButtons.cpp` | built-in non-blocking buttons |
| `examples/threeButtonMenu/ThreeButtonMenu.cpp` | 3-button layout |
| `examples/fourButtonMenu/FourButtonMenu.cpp` | 4-button layout |
| `examples/valueWrap/ValueWrap.cpp` | value wrap behavior |
| `examples/stopBeforeWrap/StopBeforeWrap.cpp` | pause-before-wrap at min/max |
| `examples/blinkingDot/BlinkingDot.cpp` | DMX/status blinking dot |
| `examples/scrollingLabels/ScrollingLabels.cpp` | long label scrolling |
| `examples/editableValueBlink/EditableValueBlink.cpp` | blinking active value |
| `examples/dotAbstraction/DotAbstraction.cpp` | named dot masks |
| `examples/temporaryMessage/TemporaryMessage.cpp` | non-blocking temporary message |
| `examples/idleJump/IdleJump.cpp` | `configureIdleJump()` modes |
| `examples/storageBinding/StorageBinding.cpp` | custom storage callbacks |
| `examples/settingsSync/SettingsSync.cpp` | settings struct sync |
| `examples/dirtyFlag/DirtyFlag.cpp` | dirty flag workflow |
| `examples/saveOnLeave/SaveOnLeave.cpp` | save-on-leave workflow |
| `examples/automaticStorage/AutomaticStorage.cpp` | ESP32 NVS / Arduino EEPROM automatic storage |

---

## Migration notes

### v2.1.0 to v2.1.1

- `configureUseStorage()` now has optional EEPROM area arguments:

```cpp
menu.configureUseStorage(true, "myFixtureMenu", true, 128, 256);
```

- `configureStorageArea()` was added for Arduino/AVR projects that need a reserved EEPROM window.
- Automatic storage no longer writes when the stored value already equals the current value.
- ESP32 storage remains isolated by NVS namespace.
- EEPROM records are now namespace-tagged and bounded to the configured storage area.
- README now includes `configureIdleJump()`, `getValue()`, and a more complete API reference.

### v2.0.2 to v2.1.x

v2.1.x is intended to be backwards compatible with v2.0.2 sketches.

New optional helpers were added. Existing code does not need to change unless you want scrolling, blinking, temporary-message, dot-name, idle-jump, or storage features.

### v1.x to v2.x

- Prefer `const char*` labels: `MenuObject item("Addr");`
- `String` labels still work through the compatibility constructor, but static labels are faster and smaller.
- Navigation methods now return `bool` so sketches can know whether something changed.
- Use `forceRefresh()` if external display code writes to the TM1637 and the menu must redraw afterwards.
- Use `configureButtonInput()` for simple non-blocking button projects, or keep your own button system and call `enterMenu()`, `exitMenu()`, `nextItem()`, and `previousItem()` manually.

---

## Roadmap

See `ROADMAP.md` for completed v2.0.1, v2.0.2, v2.1.0, v2.1.1 work and possible v2.2.0 cleanup ideas.
