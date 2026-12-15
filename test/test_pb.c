/**
 * @file        test_pb.c
 * @brief       Host unit tests for pb, over pins and a clock the tests move by hand.
 *
 * @author      Nima Askari (NimaLTD)
 * @website     https://nimaltd.com
 * @email       nima.askari@gmail.com
 * @github      https://www.github.com/nimaltd
 *
 * @copyright   (c) 2026 Nima Askari (NimaLTD)
 *              SPDX-License-Identifier: Apache-2.0
 *              See LICENSE.md in the project root for the full license text.
 *
 * @note        A button here goes to ground, so it reads low while pressed,
 *              unless a test says otherwise. Every test starts at a tick of
 *              1000, with both pins high.
 */

/*
 * ****************************************************************************************************
 * Includes
 * ****************************************************************************************************
*/

#include <setjmp.h>
#include <stdbool.h>
#include <string.h>

#include "pb.h"
#include "unity.h"

/*
 * ****************************************************************************************************
 * Macros
 * ****************************************************************************************************
*/

#define PIN_A               GPIO_PIN_3
#define PIN_B               GPIO_PIN_4

#define START               1000U

#define LOG_MAX             256U

/*
 * ****************************************************************************************************
 * Types
 * ****************************************************************************************************
*/

/*****************************************************************************************************/
/**
 * @brief One event pb_read() gave, and when.
 */
typedef struct
{
    pb_event_t event; /**< What it was.             */
    uint32_t   at;    /**< The tick it was read at. */

} entry_t;

/*
 * ****************************************************************************************************
 * Variables
 * ****************************************************************************************************
*/

static GPIO_TypeDef  port;
static uint32_t      tick;
static GPIO_PinState pin_a;
static GPIO_PinState pin_b;
static pb_t          button;
static pb_t          other;
static entry_t       events[LOG_MAX];
static uint32_t      logged;
static jmp_buf       assert_jump;
static bool          assert_armed;
static pb_t          *interrupt_scans;
static uint32_t      reads;
static uint32_t      reads_in_interrupt;

/*
 * ****************************************************************************************************
 * The HAL the library sees
 * ****************************************************************************************************
*/

uint32_t HAL_GetTick(void)
{
    return tick;
}

void test_barrier(void)
{
    if (interrupt_scans != NULL)
    {
        uint32_t before = reads;

        pb_scan(interrupt_scans);
        reads_in_interrupt += reads - before;
    }
}

GPIO_PinState HAL_GPIO_ReadPin(const GPIO_TypeDef *gpio, uint16_t pin)
{
    TEST_ASSERT_EQUAL_PTR(&port, gpio);
    TEST_ASSERT_TRUE((pin == PIN_A) || (pin == PIN_B));
    reads++;

    return (pin == PIN_A) ? pin_a : pin_b;
}

void assert_failed(uint8_t *file, uint32_t line)
{
    (void)file;
    (void)line;

    if (!assert_armed)
    {
        TEST_FAIL_MESSAGE("assert_param stopped a call that is right");
    }

    longjmp(assert_jump, 1);
}

/*
 * ****************************************************************************************************
 * Helpers
 * ****************************************************************************************************
*/

/* Take every event the button has, as a loop would. */
static void take(pb_t *handle)
{
    pb_event_t event = pb_read(handle);

    while (event != PB_EVENT_NONE)
    {
        TEST_ASSERT_TRUE(logged < LOG_MAX);
        events[logged].event = event;
        events[logged].at    = tick;
        logged++;
        event = pb_read(handle);
    }
}

/* Let ms go by, with a pb_scan() every step ms, and a pb_read() after each one when
   reading is true. */
static void run(pb_t *handle, uint32_t ms, uint32_t step, bool reading)
{
    for (uint32_t done = 0U; done < ms; done += step)
    {
        tick += step;
        pb_scan(handle);

        if (reading)
        {
            take(handle);
        }
    }
}

/* Run with a scan and a read every ms. */
static void wait_ms(uint32_t ms)
{
    run(&button, ms, 1U, true);
}

static void press(void)
{
    pin_a = GPIO_PIN_RESET;
}

static void release(void)
{
    pin_a = GPIO_PIN_SET;
}

static void expect(uint32_t index, pb_event_t event, uint32_t at)
{
    TEST_ASSERT_TRUE_MESSAGE(index < logged, "an event is missing");
    TEST_ASSERT_EQUAL_INT(event, events[index].event);
    TEST_ASSERT_EQUAL_UINT32(at, events[index].at);
}

/*
 * ****************************************************************************************************
 * Unity
 * ****************************************************************************************************
*/

void setUp(void)
{
    tick         = START;
    pin_a        = GPIO_PIN_SET;
    pin_b        = GPIO_PIN_SET;
    logged       = 0U;
    assert_armed = false;
    interrupt_scans    = NULL;
    reads              = 0U;
    reads_in_interrupt = 0U;
    memset(&button, 0x5A, sizeof(button));
    memset(&other, 0x5A, sizeof(other));
    memset(events, 0, sizeof(events));
}

void tearDown(void)
{
}

/*
 * ****************************************************************************************************
 * Tests: press and debounce
 * ****************************************************************************************************
*/

static void test_nothing_happens_while_nobody_presses(void)
{
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 1000U, 100U);
    wait_ms(5000U);

    TEST_ASSERT_EQUAL_UINT32(0U, logged);
    TEST_ASSERT_FALSE(pb_is_pressed(&button));
    TEST_ASSERT_EQUAL_INT(PB_EVENT_NONE, pb_read(&button));
}

static void test_a_press_counts_once_it_has_lasted_the_debounce(void)
{
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 1000U, 0U);
    wait_ms(10U);
    press();
    wait_ms(PB_DEBOUNCE_MS);

    /* Seen at the first scan after it began, at START + 11. */
    TEST_ASSERT_EQUAL_UINT32(0U, logged);
    TEST_ASSERT_FALSE(pb_is_pressed(&button));

    wait_ms(1U);
    TEST_ASSERT_EQUAL_UINT32(1U, logged);
    expect(0U, PB_EVENT_PRESS, START + 11U + PB_DEBOUNCE_MS);
    TEST_ASSERT_TRUE(pb_is_pressed(&button));
}

static void test_a_bouncing_contact_gives_one_press(void)
{
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 0U, 0U);

    for (uint32_t i = 0U; i < 6U; i++)
    {
        press();
        wait_ms(3U);
        release();
        wait_ms(2U);
    }

    press();
    wait_ms(100U);
    release();
    for (uint32_t i = 0U; i < 4U; i++)
    {
        wait_ms(4U);
        press();
        wait_ms(1U);
        release();
    }
    wait_ms(100U);

    /* The last bounce of the press came at START + 31, of the release at START + 151. */
    TEST_ASSERT_EQUAL_UINT32(2U, logged);
    expect(0U, PB_EVENT_PRESS, START + 31U + PB_DEBOUNCE_MS);
    expect(1U, PB_EVENT_CLICK, START + 151U + PB_DEBOUNCE_MS);
}

static void test_a_spike_shorter_than_the_debounce_is_no_press(void)
{
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 1000U, 0U);
    press();
    wait_ms(PB_DEBOUNCE_MS - 1U);
    release();
    wait_ms(1000U);

    TEST_ASSERT_EQUAL_UINT32(0U, logged);
    TEST_ASSERT_FALSE(pb_is_pressed(&button));
}

static void test_a_spike_while_held_neither_ends_the_press_nor_moves_the_long(void)
{
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 1000U, 0U);
    press();
    wait_ms(500U);
    release();
    wait_ms(PB_DEBOUNCE_MS - 1U);
    press();
    wait_ms(1000U);

    TEST_ASSERT_EQUAL_UINT32(2U, logged);
    expect(0U, PB_EVENT_PRESS, START + 1U + PB_DEBOUNCE_MS);
    expect(1U, PB_EVENT_LONG, START + 1U + 1000U);
    TEST_ASSERT_TRUE(pb_is_pressed(&button));
}

/*
 * ****************************************************************************************************
 * Tests: click, long and repeat
 * ****************************************************************************************************
*/

static void test_letting_go_before_the_long_is_a_click(void)
{
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 1000U, 100U);
    press();
    wait_ms(300U);
    release();
    wait_ms(300U);

    TEST_ASSERT_EQUAL_UINT32(2U, logged);
    expect(0U, PB_EVENT_PRESS, START + 1U + PB_DEBOUNCE_MS);
    expect(1U, PB_EVENT_CLICK, START + 301U + PB_DEBOUNCE_MS);
    TEST_ASSERT_FALSE(pb_is_pressed(&button));
}

static void test_the_long_comes_long_ms_after_the_press_began_and_letting_go_then_is_nothing(void)
{
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 2000U, 0U);
    press();
    wait_ms(2000U);
    TEST_ASSERT_EQUAL_UINT32(1U, logged);

    wait_ms(1U);
    TEST_ASSERT_EQUAL_UINT32(2U, logged);
    expect(1U, PB_EVENT_LONG, START + 1U + 2000U);
    TEST_ASSERT_TRUE(pb_is_pressed(&button));

    wait_ms(5000U);
    release();
    wait_ms(1000U);
    TEST_ASSERT_EQUAL_UINT32(2U, logged);
    TEST_ASSERT_FALSE(pb_is_pressed(&button));
}

static void test_letting_go_just_before_the_long_is_a_click_though_the_debounce_runs_past_it(void)
{
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 1000U, 100U);
    press();
    wait_ms(1000U - 5U);
    release();
    wait_ms(200U);

    TEST_ASSERT_EQUAL_UINT32(2U, logged);
    expect(1U, PB_EVENT_CLICK, START + 996U + PB_DEBOUNCE_MS);
}

static void test_a_short_press_after_a_long_one_is_a_click(void)
{
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 1000U, 0U);
    press();
    wait_ms(1500U);
    release();
    wait_ms(100U);
    press();
    wait_ms(100U);
    release();
    wait_ms(100U);

    TEST_ASSERT_EQUAL_UINT32(4U, logged);
    expect(2U, PB_EVENT_PRESS, START + 1601U + PB_DEBOUNCE_MS);
    expect(3U, PB_EVENT_CLICK, START + 1701U + PB_DEBOUNCE_MS);
}

static void test_the_next_press_counts_its_long_from_itself(void)
{
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 1000U, 0U);
    press();
    wait_ms(100U);
    release();
    wait_ms(2000U);
    press();
    wait_ms(1500U);

    TEST_ASSERT_EQUAL_UINT32(4U, logged);
    expect(1U, PB_EVENT_CLICK, START + 101U + PB_DEBOUNCE_MS);
    expect(2U, PB_EVENT_PRESS, START + 2101U + PB_DEBOUNCE_MS);
    expect(3U, PB_EVENT_LONG, START + 2101U + 1000U);
}

static void test_repeats_come_every_repeat_ms_while_held(void)
{
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 1000U, 100U);
    press();
    wait_ms(1350U);
    release();
    wait_ms(500U);

    TEST_ASSERT_EQUAL_UINT32(5U, logged);
    expect(0U, PB_EVENT_PRESS, START + 1U + PB_DEBOUNCE_MS);
    expect(1U, PB_EVENT_LONG, START + 1001U);
    expect(2U, PB_EVENT_REPEAT, START + 1101U);
    expect(3U, PB_EVENT_REPEAT, START + 1201U);
    expect(4U, PB_EVENT_REPEAT, START + 1301U);
}

static void test_a_repeat_waits_until_the_loop_has_taken_the_last_event(void)
{
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 1000U, 100U);
    press();
    run(&button, 3000U, 1U, false);

    /* PRESS and LONG, and no pile of repeats from the 2 s nobody read. */
    TEST_ASSERT_EQUAL_INT(PB_EVENT_PRESS, pb_read(&button));
    TEST_ASSERT_EQUAL_INT(PB_EVENT_LONG, pb_read(&button));
    TEST_ASSERT_EQUAL_INT(PB_EVENT_NONE, pb_read(&button));

    /* Overdue, so the next scan brings one, and the one after that waits again. */
    wait_ms(1U);
    TEST_ASSERT_EQUAL_UINT32(1U, logged);
    expect(0U, PB_EVENT_REPEAT, START + 3001U);
    wait_ms(99U);
    TEST_ASSERT_EQUAL_UINT32(1U, logged);
    wait_ms(1U);
    expect(1U, PB_EVENT_REPEAT, START + 3101U);
}

static void test_no_long_ms_makes_every_press_a_click_however_long(void)
{
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 0U, 100U);
    press();
    wait_ms(10000U);
    release();
    wait_ms(100U);

    TEST_ASSERT_EQUAL_UINT32(2U, logged);
    expect(0U, PB_EVENT_PRESS, START + 1U + PB_DEBOUNCE_MS);
    expect(1U, PB_EVENT_CLICK, START + 10001U + PB_DEBOUNCE_MS);
}

static void test_no_repeat_ms_gives_the_long_alone(void)
{
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 500U, 0U);
    press();
    wait_ms(10000U);

    TEST_ASSERT_EQUAL_UINT32(2U, logged);
    expect(1U, PB_EVENT_LONG, START + 501U);
}

static void test_a_button_to_the_supply_is_pressed_while_high(void)
{
    pin_a = GPIO_PIN_RESET;
    pb_init(&button, &port, PIN_A, GPIO_PIN_SET, 1000U, 0U);
    wait_ms(100U);
    TEST_ASSERT_EQUAL_UINT32(0U, logged);

    pin_a = GPIO_PIN_SET;
    wait_ms(100U);
    pin_a = GPIO_PIN_RESET;
    wait_ms(100U);

    TEST_ASSERT_EQUAL_UINT32(2U, logged);
    expect(0U, PB_EVENT_PRESS, START + 101U + PB_DEBOUNCE_MS);
    expect(1U, PB_EVENT_CLICK, START + 201U + PB_DEBOUNCE_MS);
}

/*
 * ****************************************************************************************************
 * Tests: the queue
 * ****************************************************************************************************
*/

static void test_events_wait_in_order_and_one_with_no_room_is_lost(void)
{
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 0U, 0U);

    /* Five clicks make ten events, and there is room for PB_EVENTS - 1. */
    for (uint32_t i = 0U; i < 5U; i++)
    {
        press();
        run(&button, 50U, 1U, false);
        release();
        run(&button, 50U, 1U, false);
    }

    for (uint32_t i = 0U; i < (PB_EVENTS - 1U); i++)
    {
        TEST_ASSERT_EQUAL_INT(((i % 2U) == 0U) ? PB_EVENT_PRESS : PB_EVENT_CLICK, pb_read(&button));
    }

    TEST_ASSERT_EQUAL_INT(PB_EVENT_NONE, pb_read(&button));

    /* Room again for the next press. */
    press();
    wait_ms(50U);
    TEST_ASSERT_EQUAL_UINT32(1U, logged);
    expect(0U, PB_EVENT_PRESS, START + 501U + PB_DEBOUNCE_MS);
}

static void test_the_queue_goes_round_and_round(void)
{
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 0U, 0U);

    for (uint32_t i = 0U; i < (5U * PB_EVENTS); i++)
    {
        press();
        wait_ms(50U);
        release();
        wait_ms(50U);
    }

    TEST_ASSERT_EQUAL_UINT32(10U * PB_EVENTS, logged);
    for (uint32_t i = 0U; i < logged; i++)
    {
        TEST_ASSERT_EQUAL_INT(((i % 2U) == 0U) ? PB_EVENT_PRESS : PB_EVENT_CLICK, events[i].event);
    }
}

/*
 * ****************************************************************************************************
 * Tests: how it is called
 * ****************************************************************************************************
*/

static void test_a_call_every_10_ms_sees_a_press_of_30_ms_at_its_worst(void)
{
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 0U, 0U);
    run(&button, 10U, 10U, true);

    /* It begins just after the scan at START + 10 and ends just after the one at
       START + 40, so each scan sees it 10 ms late. */
    press();
    run(&button, 30U, 10U, true);
    release();
    run(&button, 100U, 10U, true);

    TEST_ASSERT_EQUAL_UINT32(2U, logged);
    expect(0U, PB_EVENT_PRESS, START + 40U);
    expect(1U, PB_EVENT_CLICK, START + 70U);
}

static void test_a_call_every_10_ms_misses_a_press_of_15_ms(void)
{
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 0U, 0U);
    run(&button, 10U, 10U, true);
    press();
    run(&button, 10U, 10U, true);
    release();
    run(&button, 100U, 10U, true);

    TEST_ASSERT_EQUAL_UINT32(0U, logged);
}

static void test_times_hold_across_the_wrap_of_the_tick(void)
{
    tick = 0xFFFFFFFFU - 500U;
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 1000U, 100U);
    press();
    wait_ms(1150U);

    TEST_ASSERT_EQUAL_UINT32(3U, logged);
    expect(0U, PB_EVENT_PRESS, 0xFFFFFFFFU - 499U + PB_DEBOUNCE_MS);
    expect(1U, PB_EVENT_LONG, 0xFFFFFFFFU - 499U + 1000U);
    expect(2U, PB_EVENT_REPEAT, 0xFFFFFFFFU - 499U + 1100U);
}

static void test_a_button_held_at_init_is_a_press_from_then_on(void)
{
    press();
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 5000U, 0U);
    TEST_ASSERT_FALSE(pb_is_pressed(&button));
    wait_ms(6000U);

    TEST_ASSERT_EQUAL_UINT32(2U, logged);
    expect(0U, PB_EVENT_PRESS, START + 1U + PB_DEBOUNCE_MS);
    expect(1U, PB_EVENT_LONG, START + 1U + 5000U);
}

static void test_a_scan_before_init_leaves_a_zeroed_button_alone(void)
{
    memset(&button, 0, sizeof(button));
    press();
    run(&button, 100U, 1U, true);

    TEST_ASSERT_EQUAL_UINT32(0U, logged);
    TEST_ASSERT_FALSE(pb_is_pressed(&button));
}

static void test_an_interrupt_scan_during_init_leaves_the_button_alone(void)
{
    /* A button of garbage, and pb_scan() at each barrier of pb_init(). */
    press();
    interrupt_scans = &button;
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 1000U, 0U);
    interrupt_scans = NULL;

    TEST_ASSERT_EQUAL_UINT32(0U, reads_in_interrupt);
    wait_ms(100U);
    TEST_ASSERT_EQUAL_UINT32(1U, logged);
    expect(0U, PB_EVENT_PRESS, START + 1U + PB_DEBOUNCE_MS);
}

static void test_init_again_forgets_what_was_waiting(void)
{
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 1000U, 0U);
    press();
    run(&button, 1100U, 1U, false);
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 1000U, 0U);

    TEST_ASSERT_EQUAL_INT(PB_EVENT_NONE, pb_read(&button));
    TEST_ASSERT_FALSE(pb_is_pressed(&button));
}

static void test_init_again_while_held_takes_the_press_from_then_on(void)
{
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 1000U, 0U);
    press();
    wait_ms(500U);
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 1000U, 0U);
    wait_ms(1500U);

    TEST_ASSERT_EQUAL_UINT32(3U, logged);
    expect(1U, PB_EVENT_PRESS, START + 501U + PB_DEBOUNCE_MS);
    expect(2U, PB_EVENT_LONG, START + 501U + 1000U);
}

static void test_two_buttons_keep_apart_and_tell_when_both_are_held(void)
{
    pb_init(&button, &port, PIN_A, GPIO_PIN_RESET, 1000U, 0U);
    pb_init(&other, &port, PIN_B, GPIO_PIN_RESET, 0U, 0U);

    press();
    pin_b = GPIO_PIN_RESET;
    for (uint32_t i = 0U; i < 1100U; i++)
    {
        tick++;
        pb_scan(&button);
        pb_scan(&other);
    }

    TEST_ASSERT_TRUE(pb_is_pressed(&button));
    TEST_ASSERT_TRUE(pb_is_pressed(&other));
    TEST_ASSERT_EQUAL_INT(PB_EVENT_PRESS, pb_read(&other));
    TEST_ASSERT_EQUAL_INT(PB_EVENT_NONE, pb_read(&other));
    TEST_ASSERT_EQUAL_INT(PB_EVENT_PRESS, pb_read(&button));
    TEST_ASSERT_EQUAL_INT(PB_EVENT_LONG, pb_read(&button));

    pin_b = GPIO_PIN_SET;
    for (uint32_t i = 0U; i < 100U; i++)
    {
        tick++;
        pb_scan(&button);
        pb_scan(&other);
    }

    TEST_ASSERT_TRUE(pb_is_pressed(&button));
    TEST_ASSERT_FALSE(pb_is_pressed(&other));
    TEST_ASSERT_EQUAL_INT(PB_EVENT_CLICK, pb_read(&other));
    TEST_ASSERT_EQUAL_INT(PB_EVENT_NONE, pb_read(&button));
}

static void test_a_wrong_argument_is_stopped_by_assert(void)
{
    static pb_t *volatile handle;
    static volatile int   which;
    static volatile int   stopped;

    stopped      = 0;
    assert_armed = true;

    for (which = 0; which < 6; which++)
    {
        if (setjmp(assert_jump) == 0)
        {
            handle = NULL;
            switch (which)
            {
            case 0:
                pb_init(handle, &port, PIN_A, GPIO_PIN_RESET, 0U, 0U);
                break;
            case 1:
                pb_init(&button, NULL, PIN_A, GPIO_PIN_RESET, 0U, 0U);
                break;
            case 2:
                pb_init(&button, &port, PIN_A, (GPIO_PinState)2, 0U, 0U);
                break;
            case 3:
                pb_scan(handle);
                break;
            case 4:
                (void)pb_read(handle);
                break;
            default:
                (void)pb_is_pressed(handle);
                break;
            }
        }
        else
        {
            stopped++;
        }
    }

    TEST_ASSERT_EQUAL_INT(6, stopped);
}

/*
 * ****************************************************************************************************
 * main
 * ****************************************************************************************************
*/

int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(test_nothing_happens_while_nobody_presses);
    RUN_TEST(test_a_press_counts_once_it_has_lasted_the_debounce);
    RUN_TEST(test_a_bouncing_contact_gives_one_press);
    RUN_TEST(test_a_spike_shorter_than_the_debounce_is_no_press);
    RUN_TEST(test_a_spike_while_held_neither_ends_the_press_nor_moves_the_long);

    RUN_TEST(test_letting_go_before_the_long_is_a_click);
    RUN_TEST(test_the_long_comes_long_ms_after_the_press_began_and_letting_go_then_is_nothing);
    RUN_TEST(test_letting_go_just_before_the_long_is_a_click_though_the_debounce_runs_past_it);
    RUN_TEST(test_a_short_press_after_a_long_one_is_a_click);
    RUN_TEST(test_the_next_press_counts_its_long_from_itself);
    RUN_TEST(test_repeats_come_every_repeat_ms_while_held);
    RUN_TEST(test_a_repeat_waits_until_the_loop_has_taken_the_last_event);
    RUN_TEST(test_no_long_ms_makes_every_press_a_click_however_long);
    RUN_TEST(test_no_repeat_ms_gives_the_long_alone);
    RUN_TEST(test_a_button_to_the_supply_is_pressed_while_high);

    RUN_TEST(test_events_wait_in_order_and_one_with_no_room_is_lost);
    RUN_TEST(test_the_queue_goes_round_and_round);

    RUN_TEST(test_a_call_every_10_ms_sees_a_press_of_30_ms_at_its_worst);
    RUN_TEST(test_a_call_every_10_ms_misses_a_press_of_15_ms);
    RUN_TEST(test_times_hold_across_the_wrap_of_the_tick);
    RUN_TEST(test_a_button_held_at_init_is_a_press_from_then_on);
    RUN_TEST(test_a_scan_before_init_leaves_a_zeroed_button_alone);
    RUN_TEST(test_an_interrupt_scan_during_init_leaves_the_button_alone);
    RUN_TEST(test_init_again_forgets_what_was_waiting);
    RUN_TEST(test_init_again_while_held_takes_the_press_from_then_on);
    RUN_TEST(test_two_buttons_keep_apart_and_tell_when_both_are_held);
    RUN_TEST(test_a_wrong_argument_is_stopped_by_assert);

    return UNITY_END();
}
