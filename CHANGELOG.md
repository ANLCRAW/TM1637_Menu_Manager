# Changelog

All notable changes to TM1637 Menu Manager are documented here.

## [2.1.2] - 14-06-2026

### Added

- Added `MenuManager::configureButtonDebounce(uint16_t debounceMs, bool rejectMultiKey)`.
- Added stable-mask filtering for built-in `TM16xxButtons` polling.

### Fixed

- Prevents a one-poll TM1637 key-scan bounce or ambiguous multi-key scan from being interpreted by action priority order. This fixes cases where a physical UP/DOWN press could briefly act as BACK/ENTER.

### Compatibility

- Existing sketches keep the immediate pre-2.1.2 behavior until `configureButtonDebounce()` is called.
- Use `configureButtonDebounce(0, false)` to disable filtering explicitly.
- ENTER/BACK remain edge-triggered and UP/DOWN repeat behavior remains configurable with `configureButtonRepeat()`.

## [2.1.1] - 10-06-2026

### Added

- Added `MenuManager::configureStorageArea()` to reserve a bounded EEPROM window for menu records.
- Extended `MenuManager::configureUseStorage()` with optional EEPROM start offset and size arguments.
- Added `examples/idleJump/IdleJump.cpp` showing `configureIdleJump()` reset, jump-to-menu, and dark-screen modes.
- Added `examples/getAccelerationSteps/GetAccelerationSteps.cpp` to keep the acceleration example available in the package.
- Expanded the README with a more complete API reference, including getters such as `MenuObject::getValue()`.

### Changed

- Bumped version macros and metadata to `2.1.1`.
- Automatic storage now checks the stored value before writing. If the value is already identical, the library marks the value clean but skips the physical NVS/EEPROM write.
- Custom storage via `bindStorage()` now also skips saving when a load callback confirms the stored value is already identical.
- ESP32 storage remains isolated by the configured NVS namespace.
- Arduino/AVR EEPROM storage now uses namespace-tagged records and only scans/writes inside the configured EEPROM storage area.
- Auto-save on leaving a dirty value item is handled inside the library for both built-in button handling and direct `exitMenu()` calls.
- Documentation now explains how to prevent NVS/EEPROM collisions with other code by using a project-specific namespace and EEPROM window.

### Compatibility

- Existing `configureUseStorage(true)` sketches still compile.
- For Arduino/AVR projects that also use EEPROM elsewhere, reserve a dedicated range with `configureUseStorage(true, "myFixtureMenu", true, 128, 256)` or `configureStorageArea(128, 256)`.

## [2.1.0] - 10-06-2026

### Added

- Added v2.1.0 display behavior helpers:
  - `configureScrollingLabels()`
  - `setScrollingLabelsEnabled()`
  - `getScrollingLabelsEnabled()`
  - `configureEditableValueBlink()`
  - `setEditableValueBlinkEnabled()`
  - `getEditableValueBlinkEnabled()`
  - `showTemporaryMessage()`
  - `clearTemporaryMessage()`
  - `MenuDotMask` named dot masks
  - `MenuManager::dotFromPosition()`
  - `MenuManager::dots()`
- Added v2.1.0 storage integration helpers:
  - `MenuObject::bindStorage()`
  - `MenuObject::unbindStorage()`
  - `MenuObject::loadValueFromStorage()`
  - `MenuObject::saveValueToStorage()`
  - `MenuObject::getStorageKey()`
  - `MenuObject::hasStorageBinding()`
  - `MenuObject::isValueDirty()`
  - `MenuObject::setValueDirty()`
  - `MenuObject::markValueClean()`
  - `MenuManager::saveCurrentValueToStorage()`
  - `MenuManager::loadCurrentValueFromStorage()`
  - `MenuManager::saveAllDirtyValues()`
  - `MenuManager::saveAllValuesToStorage()`
  - `MenuManager::loadAllValuesFromStorage()`
  - `MenuManager::configureUseStorage()`
  - `MenuManager::getUseStorage()`
  - `MenuManager::configureShowTemporaryMessageOnSave()`
  - `MenuManager::clearShowTemporaryMessageOnSave()`
- Added built-in automatic storage backend: ESP32 uses NVS/Preferences; Arduino/AVR uses EEPROM records.
- Added optional save feedback message that is disabled by default and enabled with `configureShowTemporaryMessageOnSave("SAVE", 700)`.
- Added one example for every v2.1.0 roadmap bit:
  - `examples/scrollingLabels/ScrollingLabels.cpp`
  - `examples/editableValueBlink/EditableValueBlink.cpp`
  - `examples/dotAbstraction/DotAbstraction.cpp`
  - `examples/temporaryMessage/TemporaryMessage.cpp`
  - `examples/storageBinding/StorageBinding.cpp`
  - `examples/settingsSync/SettingsSync.cpp`
  - `examples/dirtyFlag/DirtyFlag.cpp`
  - `examples/saveOnLeave/SaveOnLeave.cpp`
  - `examples/automaticStorage/AutomaticStorage.cpp`

### Changed

- Bumped version macros and metadata to `2.1.0`.
- Updated README, ROADMAP, `keywords.txt`, and `library.properties` for the v2.1.0 feature set.
- Value items now track a dirty flag when `setValue()`, `incrementValue()`, or `decrementValue()` changes the value.
- Long menu labels can now be displayed with a non-blocking 4-character scroll window.
- Temporary messages now allow save/error/done feedback without using `delay()`.

### Compatibility

- v2.1.0 is intended to remain compatible with v2.0.2 sketches.
- Storage helpers are optional. With `configureUseStorage(true)`, ESP32 uses NVS/Preferences and Arduino/AVR uses EEPROM. Custom callbacks with `bindStorage()` still override the built-in backend per value item.

## [2.0.2] - 10-06-2026

### Added

- Added built-in non-blocking `TM16xxButtons` handling:
  - `configureButtonInput()`
  - `updateButtonsNonBlocking()`
  - `configureButtonRepeat()`
  - `setButtonInputEnabled()`
  - `repeatHeldButton()`
- Added edge-triggered ENTER/BACK behavior in the built-in button helper.
- Added repeat-on-hold behavior for UP/DOWN.
- Added per-value wrapping with `MenuObject::setValueWrap()`.
- Added stop-before-wrap behavior with `MenuObject::configureValueStopBeforeWrap()`.
- Extended `bindValue()` with wrap and pause-before-wrap parameters.
- Added non-blocking blinking dot support:
  - `configureBlinkingDot()`
  - `setBlinkingDotEnabled()`
  - `clearBlinkingDot()`
  - `getBlinkingDotEnabled()`
  - `getBlinkingDotState()`
- Added pointer-driven blinking dot state and optional `blinkWhenSleep` behavior.

### Changed

- Made `setBlinkingDotEnabled(dmxPresent)` safe to call every loop without restarting the blink timer.
- Removed `delay()` from the updated button/value examples.

## [2.0.1] - 10-06-2026

### Added

- Added optional callbacks for menu enter, menu leave, and value-change events.
- Added numeric value binding with `bindValue()`.
- Added `incrementCurrentValue()`, `decrementCurrentValue()`, and `setCurrentValue()`.
- Added optional navigation wrap/no-wrap mode.
- Added `getAccelerationSteps()` for long-press acceleration.
- Added display timeout and idle jump helpers.
- Added 3-button and 4-button examples.

## [2.0.0] - 10-06-2026

### Changed

- Reworked the v1.1 library into a lighter v2 core.
- Replaced normal `String` label storage with `const char*` label storage.
- Kept a compatibility constructor for sketches that still pass Arduino `String` objects.
- Added display redraw caching.
- Reworked menu stack handling with small integer indexes.
- Added version macros.

### Documentation

- Added README, ROADMAP, CHANGELOG, and keywords updates for the v2 line.
