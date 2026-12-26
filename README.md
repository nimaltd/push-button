# 🔘 push-button

[![CI](https://github.com/nimaltd/push-button/actions/workflows/ci.yml/badge.svg)](https://github.com/nimaltd/push-button/actions/workflows/ci.yml)
[![Stars](https://img.shields.io/github/stars/nimaltd/push-button?style=social)](https://github.com/nimaltd/push-button)
[![License](https://img.shields.io/badge/license-Apache--2.0-blue)](LICENSE.md)

Push buttons on any GPIO pin, written in C for the STM32 HAL.

Each button tells you when it is pressed, clicked, held long, and held longer still, with the bounce of its contact left out. It needs no timer and no interrupt: the main loop looks at the pins as it comes round. It works on any STM32 family, bare metal or with any RTOS.

---

## ✨ What you get

- Four events: `PRESS`, `CLICK`, `LONG` and `REPEAT`, the last for a value that counts on while a button is held
- Debounced by time, so a bouncing contact and a spike of noise are no press
- The times of `LONG` and `REPEAT` for each button, as you need them
- Buttons to ground or to the supply
- `pb_scan()` and `pb_read()` in the loop, and nothing else to set up
- For a loop that is busy for long, `pb_scan()` in the interrupt of any timer, with no lock between the two. Events wait for the loop
- Two settings, in `pb_config.h`: the debounce time and how many events wait. An update keeps them
- Small: 370 bytes of flash, and 44 bytes of RAM for each button
- Unit tested on every commit, and run on a real board

---

## 📁 Layout

```
src/    pb.h, pb.c, pb_config.h, pb_version.h
test/   host unit tests, run on a PC
```

Installed into a project, the code keeps its `src/` folder, with your `pb_config.h` beside `pb.h`, and the README, changelog and licence files around it. There is no `test/`: the section below about the tests refers to this repository, not to an installed copy.

`pb_version.h` is for code that needs to know the version: `#if PB_VERSION >= PB_VERSION_OF(2, 0, 0)`, or `PB_VERSION_STRING` to print it.

---

## ⚙️ Installing it

[libNIMA](https://github.com/nimaltd/libNIMA) copies the library into your project, `pb_config.h` included, and adds it to your CMake, STM32CubeIDE, Keil, IAR or Makefile project for you. Your project file is backed up first.

Get it once per machine from [its releases page](https://github.com/nimaltd/libNIMA/releases/latest): the installer for Windows, macOS or Linux, which puts the `libnima` command on your PATH as well.

Then, from the root of your STM32 project:

```bash
libnima nimaltd/push-button
```

### From a downloaded zip

Downloaded this repository with **Code**, **Download ZIP**? Give libNIMA the zip in place of `nimaltd/push-button`, with no need to unpack it:

```bash
libnima D:/Downloads/push-button-main.zip
```

Only the files the library needs are copied into your project, and the zip is left alone. An unpacked folder works the same way. [libNIMA's README](https://github.com/nimaltd/libNIMA#using-it) has every option, and how to install on a machine with no internet at all.

### Updating, and pinning a version

Run the same command again. Every file is replaced, and your settings in `pb_config.h` are kept: whatever is between `USER CODE BEGIN PB_CONFIGURATION` and `USER CODE END PB_CONFIGURATION`. Anything you changed outside those lines is saved to a `.bak` file first.

By default you get the newest code on `main`. To hold a project on one version, add `--ref` with a commit:

```bash
libnima nimaltd/push-button --ref be965c6
```

### Or copy the files in by hand

1. Copy `src/pb.h`, `src/pb_config.h` and `src/pb_version.h` into your project's `Core/Inc`
2. Copy `src/pb.c` into your project's `Core/Src`

### Or add the whole repository to a CMake build

If you keep this repository as a submodule rather than installing it:

```cmake
add_subdirectory(pb)
target_link_libraries(${CMAKE_PROJECT_NAME} nimaltd::pb)
```

`target_link_libraries` has no `PRIVATE` on purpose. CubeMX links your application without one, and CMake refuses to mix the two forms on one target.

The target is INTERFACE, the same kind `libnima` writes: the sources compile as part of your own target, so they find `main.h` and the HAL with your include paths and defines.

---

## 🔌 Wiring and CubeMX

A button between the pin and ground is the usual way. In CubeMX, set the pin to **GPIO_Input** with **Pull-up**, and give it a name, such as `KEY_OK`. For a button to the supply, take **Pull-down**, and `GPIO_PIN_SET` in `pb_init()`.

A long wire picks up noise, from a relay or a motor nearby. An external pull up of 4.7k makes it a lot quieter than the internal one of about 40k, and 100 nF from the pin to ground quieter still.

---

## 🚀 Getting started

Each button gets a `pb_t`, and `pb_init()` with its pin:

```c
#include "pb.h"

pb_t key_ok;

int main(void)
{
    /* ... HAL init, MX_GPIO_Init() ... */

    /* Pressed when low. LONG after 2 s, and no REPEAT. */
    pb_init(&key_ok, KEY_OK_GPIO_Port, KEY_OK_Pin, GPIO_PIN_RESET, 2000, 0);

    while (1)
    {
        pb_scan(&key_ok);

        switch (pb_read(&key_ok))
        {
        case PB_EVENT_CLICK:
            /* A short press. */
            break;
        case PB_EVENT_LONG:
            /* Held for 2 s, and still held. */
            break;
        default:
            break;
        }
    }
}
```

`pb_scan()` looks at the pin, and `pb_read()` takes what it saw. Together in the loop they need no timer and no interrupt. The loop has to come round every 10 ms or so: a press that begins and ends while it is busy elsewhere is not seen.

### A loop that is busy for longer

With a `HAL_Delay(500)` in the loop, or a slow display, let a timer look at the pins. Any will do, TIM6 for one. In CubeMX, tick **Activated**, set **Prescaler** to the timer's clock in MHz less 1, `48-1` at 48 MHz, and **Counter Period** to `10000-1`, which is 10 ms. Then turn its interrupt on under **NVIC Settings**.

Start it after `pb_init()`:

```c
HAL_TIM_Base_Start_IT(&htim6);
```

And move `pb_scan()` from the loop to its interrupt:

```c
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim == &htim6)
    {
        pb_scan(&key_ok);
    }
}
```

Every press is seen now, whatever the loop does, and its events wait until `pb_read()` comes by.

Leave SysTick alone. It is the clock of the HAL, and of the RTOS if there is one, and what is put there holds both up.

### The events

| Event | When |
|---|---|
| `PB_EVENT_PRESS` | It has been pressed for 20 ms. The time for a click of the buzzer |
| `PB_EVENT_CLICK` | It is let go before `long_ms` |
| `PB_EVENT_LONG` | It has been held for `long_ms`. It comes once, while still held |
| `PB_EVENT_REPEAT` | Still held, `repeat_ms` after the `LONG` or the last `REPEAT` |
| `PB_EVENT_NONE` | Nothing new |

Every press brings a `PRESS`, then either a `CLICK` or a `LONG`. Letting go after a `LONG` brings nothing.

A `long_ms` of 0 makes every press a `CLICK`, however long. A `repeat_ms` of 0 gives the `LONG` alone.

### A value that counts on while held

With `pb_init(&key_up, KEY_UP_GPIO_Port, KEY_UP_Pin, GPIO_PIN_RESET, 1000, 100)`, a click counts one step. Held, it goes on after 1 s by itself, 10 steps a second:

```c
switch (pb_read(&key_up))
{
case PB_EVENT_CLICK:
case PB_EVENT_LONG:
case PB_EVENT_REPEAT:
    setpoint++;
    show(setpoint);
    break;
default:
    break;
}
```

A `REPEAT` waits until the loop has taken every event before it, so a slow loop counts slower, and never runs ahead of what the display shows.

### Debounce

A contact bounces for a few ms when it closes or opens. A pin counts as changed once it has kept its new level for 20 ms, so the bounce and spikes of noise shorter than that are no press. A switch that bounces longer gets a bigger `PB_DEBOUNCE_MS` in `pb_config.h`. The times of `LONG` and `REPEAT` count from the first change, so the 20 ms are not added to them.

### Two buttons held together

`pb_is_pressed()` tells whether a button is pressed now, after the debounce:

```c
if ((pb_read(&key_ok) == PB_EVENT_LONG) && pb_is_pressed(&key_up))
{
    /* OK held for its LONG, with UP held as well. */
}
```

### With an RTOS

Nothing to set. One thread calls `pb_scan()` and `pb_read()` and then sleeps for 10 ms, with FreeRTOS by `vTaskDelay(pdMS_TO_TICKS(10))`. Each of the two has one caller for a button, and they may be two threads.

---

## 🧰 API

| Function | What it does |
|---|---|
| `void pb_init(pb_t *handle, GPIO_TypeDef *port, uint16_t pin, GPIO_PinState pressed, uint32_t long_ms, uint32_t repeat_ms)` | Set up a button. `pressed` is the level of the pin while it is pressed |
| `void pb_scan(pb_t *handle)` | Read the pin and keep what happened. Every 1 to 10 ms |
| `pb_event_t pb_read(pb_t *handle)` | Take the oldest event, or `PB_EVENT_NONE` |
| `bool pb_is_pressed(const pb_t *handle)` | Whether it is pressed now |

Up to 7 events wait for `pb_read()`, and one that finds no room is lost. `PB_EVENTS` in `pb_config.h` sets that: 8 places, one always kept free. Each place is one byte of RAM in every `pb_t`.

`pb_scan()` and `pb_read()` may run at the same time, one in an interrupt. Two `pb_scan()` of the same button may not, nor two `pb_read()`.

A `NULL` pointer is a bug in the calling code: `assert_param()` stops at it, the way the HAL does. That needs **Enable Full Assert** in CubeMX (Project Manager, Code Generator), which defines `USE_FULL_ASSERT`. Turn it on while developing, and a `NULL` lands in `assert_failed()` with the file and line. Without it, nothing checks.

---

## 🧪 Running the tests

The tests run on your PC, not on hardware. They move the pins and the clock by hand: bouncing contacts, spikes, a slow loop, a call every 10 ms, an interrupt in the middle of `pb_init()`, and the clock running over its top after 49 days. You need cmake and any C compiler, nothing else: [Unity](https://github.com/ThrowTheSwitch/Unity) is vendored into `test/unity/`, so there is nothing to install.

One command does everything:

```bash
python test/run_tests.py
```

It configures, builds and runs the suite, then tells you plainly whether it passed. Add `--clean` to start from an empty build folder.

If you prefer doing it by hand:

```bash
cmake -S test -B test/build
cmake --build test/build
ctest --test-dir test/build --output-on-failure
```

---

## ⬆️ Coming from version 1

| Was | Is now |
|---|---|
| The pins in `PB_CONFIG`, and the times, in `pb_config.h` | `pb_init()` for each button, with its pin and times. `pb_config.h` keeps only the debounce and the event queue |
| A timer with Register Callbacks, which `pb_init()` started | `pb_scan()` in the loop, or in the interrupt of a timer you choose |
| `pb_read()` with a mask of buttons and a `long_press` bit | `pb_read(&button)`, one event of one button |
| A long press at its release | `PB_EVENT_LONG` while it is still held |
| `pb_loop()` and `pb_pressed_cb()` | `pb_read()` in the loop |
| `pb_beep_on_cb()` and `pb_beep_off_cb()` | A beep of your own at `PB_EVENT_PRESS` |
| Buttons let go together, in one event | `pb_is_pressed()` of each |
| `PB_IDLE_IS_HIGH` | The `pressed` argument of `pb_init()` |
| `pb_clear()` | `pb_init()` again |

The [changelog](CHANGELOG.md) lists what is fixed.

---

## 🛠️ Troubleshooting

**No event at all.** `pb_scan()` is not called, or before `pb_init()` only. Check with a breakpoint that the loop, or the timer, reaches it.

**Every press is a `LONG`, or nothing comes after `PRESS`.** `pressed` is the wrong way round: the button reads pressed while nobody touches it.

**Presses come by themselves.** Noise on a long wire. See [Wiring](#-wiring-and-cubemx).

**A click is missed now and then.** `pb_scan()` is called from the loop, and the loop is busy for longer than a press, as with a `HAL_Delay()`. Let [a timer](#a-loop-that-is-busy-for-longer) call it.

---

## 🤝 Contributing

Bug reports and pull requests are welcome. See [CONTRIBUTING.md](CONTRIBUTING.md) for the style rules and how to run the tests. Nothing to sign, just open a pull request.

---

## 💖 Support

I write these libraries in my own time and give them away, because good tools should be easy to get. If this one saved you an afternoon, there are two things that genuinely help:

**⭐ Star the repo.** It costs you one click, it helps other engineers find the library, and it is the main reason I keep going.

**☕ [Buy me a coffee on Ko-fi](https://ko-fi.com/nimaltd).** Any amount is a real motivation to keep writing, documenting and maintaining this work.

[![GitHub](https://img.shields.io/badge/GitHub-Follow-black?style=for-the-badge&logo=github)](https://github.com/NimaLTD)
[![YouTube](https://img.shields.io/badge/YouTube-Subscribe-red?style=for-the-badge&logo=youtube)](https://youtube.com/@nimaltd)
[![Instagram](https://img.shields.io/badge/Instagram-Follow-purple?style=for-the-badge&logo=instagram)](https://instagram.com/github.nimaltd)
[![LinkedIn](https://img.shields.io/badge/LinkedIn-Connect-blue?style=for-the-badge&logo=linkedin)](https://linkedin.com/in/nimaltd)
[![Email](https://img.shields.io/badge/Email-Contact-red?style=for-the-badge&logo=gmail)](mailto:nima.askari@gmail.com)
[![Ko-fi](https://img.shields.io/badge/Ko--fi-Support-orange?style=for-the-badge&logo=ko-fi)](https://ko-fi.com/nimaltd)

---

## 📜 License

Apache License 2.0. See [LICENSE.md](LICENSE.md).

You are free to use this in commercial and closed source products. What the license asks in return is that you keep the copyright notice and pass along the [NOTICE](NOTICE) file, so the credit travels with the code.

The test folder vendors [Unity](https://github.com/ThrowTheSwitch/Unity) under its own MIT license, kept in [test/unity/LICENSE.txt](test/unity/LICENSE.txt). It is only used for testing and is not part of what you flash to a device.
