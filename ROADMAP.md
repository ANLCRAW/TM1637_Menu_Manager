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
- Added optional pointer-driven blinking dot state, for example `configureBlinkingDot(0x01, 500, true, &dmxPresent)`.
- Added optional `blinkWhenSleep` blinking-dot behavior, for example `configureBlinkingDot(0x01, 500, true, &dmxPresent, true)`.
- Made loop-driven `setBlinkingDotEnabled(dmxPresent)` safe to call every loop.
- Added one example for every v2.0.2 roadmap feature and expanded the examples with more comments.

## v2.1.0 - Display behavior

- Optional scroll helper for labels longer than 4 digits.
- Optional blink helper for editable values.
- Better dot/colon abstraction so projects do not need to care about raw TM1637 dot masks.
- Optional helper to show temporary messages such as `SAVE`, `Err `, or `done` and then return to the active menu.

## v2.1.0 - Storage integration

- Lightweight setting binding helpers for NVS, Preferences, EEPROM, or custom storage.
- Example showing menu values synchronized with project settings.
- Optional dirty flag for save-on-change workflows.
- Optional callback example for saving only when leaving a value menu.

## v2.2.0 - Possible larger API cleanup

- Separate display adapter interface so the menu core can support other small displays.
- Optional PROGMEM label support where the display backend can read flash strings.
- More compile-time configuration for projects that need extremely small RAM usage.
- Optional typed menu item classes if the simple `MenuObject` API becomes too crowded.

## Design goals to keep

- No dynamic allocation in normal static-menu use.
- Keep menu declarations simple and readable.
- Keep button handling optional so projects can still use their own button libraries or direct calls.
- Make the common path fast on ESP32 and small AVR boards.
- Keep examples close to real production setups: DMX address, channel, static color, brightness, speed, display settings, and info menus.
