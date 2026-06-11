# Roadmap

This roadmap tracks planned and completed improvements for the TM1637 Menu Manager v2 line.

## v2.0.1 - Usability helpers - Completed

- Added optional callbacks for menu enter, menu leave, and value-change events.
- Added a built-in numeric value item helper for settings such as DMX address, brightness, speed, mode indexes, and timeout values.
- Added optional wrap/no-wrap navigation mode.
- Added a long-press acceleration helper for fast value editing.
- Added examples for 3-button and 4-button input layouts.
- Added optional configurable display timeout behavior. The display can blank after no button activity and wake on the next button press.
- Added optional configurable idle jump behavior. After no button activity, the menu can return to root or jump to a configured menu item.
- Added fast value scrolling support by combining `getAccelerationSteps()` with `incrementCurrentValue()` or `decrementCurrentValue()`.

## v2.0.2 - Non-blocking input and value-end behavior - Completed

- Made `updateButtonsNonBlocking()` and `repeatHeldButton()` part of the library. Users can enable/disable built-in button handling and configure the repeat speed.
- Added per-value wrap behavior with `MenuObject::setValueWrap()`.
- Added stop-before-wrap behavior with `MenuObject::configureValueStopBeforeWrap()`. A held button stops at the minimum/maximum first; after release, the next press can wrap if wrapping is enabled.
- Extended `bindValue()` so value wrap and pause-before-wrap can be configured in one command.
- Added non-blocking blinking dot support with `configureBlinkingDot()`, `setBlinkingDotEnabled()`, and `clearBlinkingDot()`. Useful for DMX-present or status indicators.
- Added optional pointer-driven blinking dot state, for example `configureBlinkingDot(MENU_DOT_DMX, 500, true, &dmxPresent)`.
- Added optional `blinkWhenSleep` blinking-dot behavior, for example `configureBlinkingDot(MENU_DOT_DMX, 500, true, &dmxPresent, true)`.
- Made loop-driven `setBlinkingDotEnabled(dmxPresent)` safe to call every loop.
- Added one example for every v2.0.2 roadmap feature and expanded the examples with more comments.

## v2.1.0 - Display behavior - Completed

- Added optional scroll helper for labels longer than 4 digits:
  - `configureScrollingLabels()`
  - `setScrollingLabelsEnabled()`
  - `getScrollingLabelsEnabled()`
  - Example: `examples/scrollingLabels/ScrollingLabels.cpp`
- Added optional blink helper for editable values:
  - `configureEditableValueBlink()`
  - `setEditableValueBlinkEnabled()`
  - `getEditableValueBlinkEnabled()`
  - Example: `examples/editableValueBlink/EditableValueBlink.cpp`
- Added better dot abstraction so projects do not need to care about raw TM1637 dot masks:
  - `MenuDotMask`
  - `MENU_DOT_NONE`, `MENU_DOT_1`, `MENU_DOT_2`, `MENU_DOT_3`, `MENU_DOT_4`, `MENU_DOT_ALL`
  - `MENU_DOT_DMX`, `MENU_DOT_RIGHT`, `MENU_DOT_CENTER`, `MENU_DOT_LEFT`
  - `MenuManager::dotFromPosition()`
  - `MenuManager::dots()`
  - Example: `examples/dotAbstraction/DotAbstraction.cpp`
- Added optional helper to show temporary messages such as `SAVE`, `Err `, or `done` and then return to the active menu:
  - `showTemporaryMessage()`
  - `clearTemporaryMessage()`
  - Example: `examples/temporaryMessage/TemporaryMessage.cpp`

## v2.1.0 - Storage integration - Completed

- Added built-in automatic storage plus lightweight custom setting binding helpers:
  - `MenuManager::configureUseStorage()`
  - ESP32 NVS/Preferences backend
  - Arduino/AVR EEPROM backend
  - automatic load on startup when enabled
  - automatic silent save when leaving a dirty value item
  - optional `configureShowTemporaryMessageOnSave()`
  - `MenuObject::bindStorage()`
  - `MenuObject::loadValueFromStorage()`
  - `MenuObject::saveValueToStorage()`
  - Example: `examples/storageBinding/StorageBinding.cpp`
- Added an example showing menu values synchronized with project settings:
  - `examples/settingsSync/SettingsSync.cpp`
- Added optional dirty flag for save-on-change workflows:
  - `MenuObject::isValueDirty()`
  - `MenuObject::setValueDirty()`
  - `MenuObject::markValueClean()`
  - `MenuManager::saveAllDirtyValues()`
  - Example: `examples/dirtyFlag/DirtyFlag.cpp`
- Added save-on-leave examples. Automatic storage can now do this silently inside the library:
  - `examples/saveOnLeave/SaveOnLeave.cpp`
  - `examples/automaticStorage/AutomaticStorage.cpp`
- Added manager-level storage helpers:
  - `saveCurrentValueToStorage()`
  - `loadCurrentValueFromStorage()`
  - `saveAllDirtyValues()`
  - `saveAllValuesToStorage()`
  - `loadAllValuesFromStorage()`

## v2.1.1 - Storage safety and documentation completeness - Completed

- Added a README example for `configureIdleJump()`.
- Added `examples/idleJump/IdleJump.cpp`.
- Compared the public header/API with the README and expanded the API reference so helpers such as `MenuObject::getValue()` are documented.
- Added `MenuManager::configureStorageArea()` for Arduino/AVR EEPROM projects that need to reserve a non-overlapping storage window.
- Extended `configureUseStorage()` with optional EEPROM start offset and size arguments.
- Made automatic storage skip physical NVS/EEPROM writes when the stored value is already identical. This extends flash/EEPROM lifetime.
- Made custom `bindStorage()` saving skip writes when a load callback confirms the stored value is already identical.
- Kept ESP32 storage isolated by NVS namespace.
- Added namespace-tagged EEPROM records so two menu managers can share the same reserved EEPROM window without reading each other's records.
- Added documentation explaining that EEPROM has no global allocator and that users should reserve a dedicated EEPROM range when other code also uses EEPROM.
- Cleaned version metadata and examples for v2.1.1.

## v2.2.0 - Possible larger API cleanup

- Separate display adapter interface so the menu core can support other small displays.
- Optional PROGMEM label support where the display backend can read flash strings.
- More compile-time configuration for projects that need extremely small RAM usage.
- Optional typed menu item classes if the simple `MenuObject` API becomes too crowded.
- Optional direct examples for ESP32 Preferences and AVR EEPROM if the project wants storage-backend-specific demos.

## Design goals to keep

- No dynamic allocation in normal static-menu use.
- Keep menu declarations simple and readable.
- Keep button handling optional so projects can still use their own button libraries or direct calls.
- Make the common path fast on ESP32 and small AVR boards.
- Keep examples close to real production setups: DMX address, channel, static color, brightness, speed, display settings, info menus, and storage-backed settings.
