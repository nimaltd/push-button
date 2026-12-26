# Changelog

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project follows [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [2.0.0] - 2026-12-15

Written anew. The [README](README.md) lists every old call with its new one, under
"Coming from version 1".

### Changed

- **A handle for each button**, set up by `pb_init()` with its pin, the level it has
  while pressed, and its times. `pb_config.h` keeps only two settings: the
  debounce time and how many events wait, and an update keeps them.
- **No timer of its own.** `pb_scan()` goes in the loop, or in the interrupt of a
  timer you choose for a loop that is busy for long. Version 1 took over a timer, and
  needed Register Callbacks for it. The README said SysTick at first. Move it out of
  there: that is the clock of the HAL and the RTOS.
- `pb_read()` gives one event of one button, and a long press comes while the
  button is still held, not at its release.
- Everything in a `pb_t` is the library's own, and is in its member `priv` now.
- The licence is Apache 2.0. It was GPL or commercial.
- **The `CMakeLists.txt` at the top is for your project only**, an INTERFACE
  target like the one libnima writes, so `add_subdirectory()` and one
  `target_link_libraries()` are enough. Delete the
  `target_link_libraries(pb PRIVATE stm32cubemx)` line the README asked for
  before. The host tests moved to a CMake project of their own, in `test/`.

### Added

- `PB_EVENT_PRESS`, for a click of the buzzer as the button goes down.
- `PB_EVENT_REPEAT`, for a value that counts on while a button is held.
- `pb_is_pressed()`, for two buttons held together.
- Unit tests, with CI on every commit.
- `libnima.yml`, so [libNIMA](https://github.com/nimaltd/libNIMA) can install it.

### Removed

- `PB_CONFIG` and the times in `pb_config.h`, `pb_loop()`, `pb_clear()`, and the
  callbacks `pb_pressed_cb()`, `pb_beep_on_cb()` and `pb_beep_off_cb()`.

### Fixed

- **A spike while a button was held ended the press.** Version 1 took one reading
  at the idle level as the release, so noise from a relay could turn a long press
  into a short one, or cut it in two. The pin now has to keep its level for 20 ms,
  on the way up as on the way down.

## [1.0.0] - 2025-10-21

A timer scans every button of `pb_config.h`, with a beep on each press.
