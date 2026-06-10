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

## v2.0.2 - Display behavior

- Make updateButtonsNonBlocking() and repeatHeldButton() part of the library. The option for the user is to enable/disable it and change the speed
- Add Value Wrap option per value menu item
- Add Stop Scroll option on the highest or/and lowest value - first release button before wrap (if enabled)
- Add non blocking blinking dot - user can chuse the dot posision (for example indication that dmx is pressent)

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
- Keep the library independent from button libraries.
- Make the common path fast on ESP32 and small AVR boards.
- Keep examples close to real production setups: DMX address, channel, static color, brightness, speed, display settings, and info menus.
