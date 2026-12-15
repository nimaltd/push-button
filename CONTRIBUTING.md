# Contributing

Thanks for wanting to help. Bug reports, fixes and new features are all welcome.
There is no contributor agreement to sign: under section 5 of the Apache Licence
2.0, anything you submit for inclusion is covered by the project's own licence.

## Reporting a bug

Open an issue and include the STM32 you are using, how the button is wired and
how CubeMX has its pin, where `pb_scan()` is called and how often, the times given
to `pb_init()`, what you expected and what came, and the smallest piece of code that
shows the problem. A failing test is even better, see below.

## Making a change

1. Add or update a test in `test/test_pb.c` that fails before your change and
   passes after it. The tests move the pin and the clock by hand, and every
   barrier in the library is a place where they can play an interrupt. If a
   change cannot be covered by a test, say why in the pull request.
2. Run the tests:

   ```bash
   python test/run_tests.py
   ```

   There is one build, since pb has no settings.

3. Match the existing code style. The short version: 4 spaces and no tabs, Allman
   braces, `snake_case`, every file scope name prefixed with `pb_`, a Doxygen
   block on every public function, section banners at 103 columns, and comments
   in plain 7-bit ASCII with no em dashes. A `.clang-format` in the project root
   handles the mechanical parts:

   ```bash
   clang-format -i src/pb.c src/pb.h
   ```

4. Keep the layers apart. `src/pb.h` includes only the standard headers and
   `main.h`, for the HAL's GPIO and `HAL_GetTick()`. No timer, no register and
   nothing RTOS specific belongs here. That is what lets the tests replace all of
   them on a PC.

## What CI checks

Every pull request runs two jobs, and both must be green:

- the full test suite on Ubuntu, with `-Wall -Wextra -Wpedantic -Werror -Wundef`
- a cross compile of `src/pb.c` for Cortex-M0+, M4, M7 and M33 with the same
  warning settings

Warnings are errors, so a build that warns will not merge.

## Questions

Open an issue, or reach me at nima.askari@gmail.com.
