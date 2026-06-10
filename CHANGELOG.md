# Changelog

All notable changes to this project are documented here.

## [2.0.2] - 10-06-2026

### Added

- Built-in non-blocking button helper through `configureButtonInput()` and `updateButtonsNonBlocking()`.
- Configurable held-button repeat speed through `configureButtonRepeat()`.
- Public `repeatHeldButton()` helper for projects that want to reuse the repeat timing logic.
- Edge-triggered ENTER/BACK behavior in the built-in button helper, so holding ENTER cannot repeatedly enter/exit the menu.
- Per-value wrap support through `MenuObject::setValueWrap()`.
- Stop-before-wrap support through `MenuObject::configureValueStopBeforeWrap()`. This lets a value stop at min/max while held, then wrap only after release and a new press.
- Non-blocking blinking dot support through `configureBlinkingDot()`, `setBlinkingDotEnabled()`, and `clearBlinkingDot()`.
- New examples: `nonBlockingButtons`, `valueWrap`, `stopBeforeWrap`, and `blinkingDot`.

### Changed

### Updated in same-version patch

- Extended `MenuObject::bindValue()` with optional `valueWrap`, `pauseBeforeWrapAtMin`, and `pauseBeforeWrapAtMax` arguments.
- Kept `setValueWrap()` and `configureValueStopBeforeWrap()` for backwards-compatible separate configuration.
- Added optional live-state pointer support to `configureBlinkingDot()`, for example `configureBlinkingDot(0x01, 500, true, &dmxPresent)`.
- Made `setBlinkingDotEnabled(dmxPresent)` safe to call every loop without resetting the blink timer continuously.
- Expanded the `valueWrap`, `stopBeforeWrap`, and `blinkingDot` examples with more comments and real project style usage notes.
- Added optional `blinkWhenSleep` support to `configureBlinkingDot()`, for example `configureBlinkingDot(0x01, 500, true, &dmxPresent, true)`.
- Updated the `blinkingDot` example to demonstrate display timeout/sleep while the status dot keeps blinking.

- Updated button examples to use non-blocking `updateButtonsNonBlocking()` instead of manual `delay()` debounce.
- Updated README, ROADMAP, `keywords.txt`, and `library.properties` for v2.0.2.

### Notes

- v2.0.2 remains compatible with v2.0.1 menu trees.
- Built-in button handling is optional. Existing sketches can keep calling `enterMenu()`, `exitMenu()`, `nextItem()`, and `previousItem()` manually.

## [2.0.1] - 10-06-2026

### Added

- Optional callbacks for menu enter, menu leave, and value-change events.
- Built-in numeric value item helper through `MenuObject::bindValue()`.
- `incrementCurrentValue()`, `decrementCurrentValue()`, `setCurrentValue()`, and `showCurrentValue()` helpers in `MenuManager`.
- Optional wrap/no-wrap navigation through `setNavigationWrap()`.
- Long-press acceleration helper through `getAccelerationSteps()`.
- Configurable display timeout helper through `configureDisplayTimeout()` and `tick()`.
- Configurable idle jump helper through `configureIdleJump()` and `tick()`.
- `notifyActivity()` and `isDisplaySleeping()` helpers for external button/display handling.
- New examples for value editing, 3-button navigation, and 4-button navigation.

### Changed

- Updated README with v2.0.1 API documentation and examples.
- Updated ROADMAP to mark the v2.0.1 usability-helper goals as completed.
- Updated `library.properties` to version 2.0.1.
- Updated `keywords.txt` with new public methods, callback types, and idle constants.

### Notes

- The default navigation behavior still wraps around, matching v2.0.0 behavior.
- Value helpers are optional. Existing manual value-menu code still works.
- The display timeout and idle jump helpers only run when the sketch calls `menu.tick()` from `loop()`.

## [2.0.0] - 10-06-2026

### Changed

- Reworked the internal menu label storage for lower memory use and faster access.
- `MenuObject::getName()` now returns `const char*` instead of `String`.
- Navigation methods now return `bool` to indicate whether a movement happened.
- Replaced wider navigation indexes with `uint8_t` values.
- Reworked `jumpToMenu()` so it selects the requested target item in its parent menu.
- Renamed compile-time debug options to `TM1637_MENU_DEBUG` and `TM1637_MENU_DEBUG_EXTRA`.
- Updated examples to match the v2 API.
- Updated `library.properties` metadata for v2.0.0.

### Added

- `TM1637_MENU_MANAGER_VERSION` and numeric version macros.
- Configurable `TM1637_MENU_MAX_SUBMENUS`.
- Configurable `TM1637_MENU_MAX_DEPTH`.
- Optional display redraw cache with `TM1637_MENU_ENABLE_DISPLAY_CACHE`.
- `forceRefresh()` to force a TM1637 redraw after display reconfiguration.
- `resetToRoot()` helper.
- `getRootMenu()`, `getCurrentContainer()`, and `getDepth()` helpers.
- `MenuObject::getNameString()` for compatibility with code that still needs `String`.
- `MenuObject::setName()`, `setDot()`, `setSubMenu()`, `clearSubMenus()`, and `hasSubMenus()`.
- `ROADMAP.md`.

### Fixed

- Stack initialization now uses the configured maximum depth instead of a hardcoded smaller value.
- Bounds checks are stricter for submenu indexes and navigation depth.
- Repeated display writes with identical text/dot can now be skipped.
- The manager no longer relies on the current menu as a temporary root when jumping.

### Breaking / migration notes

- Code using `getName().c_str()` must be changed to `getName()`.
- Code that requires a `String` can use `getNameString()`.
- Deep trees above the default depth of 8 need `-DTM1637_MENU_MAX_DEPTH=<value>`.

## [1.x] - Previous releases

### Existing behavior

- Basic hierarchical menu navigation.
- TM1637 display output through `setDisplayToString()`.
- Stack-based enter/exit handling.
- Direct `jumpToMenu()` support.
