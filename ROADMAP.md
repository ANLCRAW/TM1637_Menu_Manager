# Roadmap

This roadmap tracks possible future improvements after the v2.0.0 performance rewrite.

## v2.0.1 - Usability helpers

- Optional callbacks for menu enter, menu leave, and value edit events.
- Built-in value item helper for numeric settings such as DMX address, brightness, speed, and mode indexes.
- Optional wrap/no-wrap navigation mode.
- Optional long-press acceleration helper for fast value editing.
- More examples for 3-button and 4-button input layouts.
- Add optional configurable display timeout time (display off) until button is pressed go back to the recent menu or got to root option
- Add optional configurable display jump to menu, when after x time no buttons are pressed, go back the the recent menu or go to root option

## v2.0.2 - Display behavior

- Optional scroll helper for labels longer than 4 digits.
- Optional blink helper for editable values.
- Better dot/colon abstraction so projects do not need to care about raw TM1637 dot masks.
- Optional display timeout / eco-mode helper.

## v2.1.0 - Storage integration

- Lightweight setting binding helpers for NVS, Preferences, or custom storage.
- Example showing menu values synchronized with project settings.
- Optional dirty flag for save-on-change workflows.

## v2.2.0 - Possible larger API cleanup

- Separate display adapter interface so the menu core can support other small displays.
- Optional PROGMEM label support where the display backend can read flash strings.
- More compile-time configuration for projects that need extremely small RAM usage.

## Design goals to keep

- No dynamic allocation in normal static-menu use.
- Keep menu declarations simple and readable.
- Keep the library independent from button libraries.
- Make the common path fast on ESP32 and small AVR boards.
