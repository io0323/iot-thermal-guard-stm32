/* diag：集める内容と飽和（第7章） */
#include "diag.h"
#include "sat.h"
#include "unity.h"

void setUp(void) {}
void tearDown(void) {}

static void test_collect_copies_all(void)
{
    link_counters_t lc = {1u, 2u, 3u, 4u, 5u, 6u};
    sched_task_t tasks[DIAG_TASK_COUNT] = {0};
    for (size_t i = 0; i < DIAG_TASK_COUNT; i++) {
        tasks[i].max_cycles = (uint32_t)(100u + i);
    }
    sched_t s = {.tasks = tasks, .count = DIAG_TASK_COUNT, .tick = NULL, .overruns = 7u, .max_loop_cycles = 999u};
    diag_sources_t src = {RESET_WATCHDOG, 3u, &lc, &s, 8u, 9u, 10u, 11u, {12u, 13u, 1400u}, 84u};
    diag_t d;
    diag_collect(&d, &src);
    TEST_ASSERT_EQUAL_UINT8(RESET_WATCHDOG, d.reset_reason);
    TEST_ASSERT_EQUAL_UINT16(3u, d.reset_count);
    TEST_ASSERT_EQUAL_UINT16(1u, d.rx_cobs_errors);
    TEST_ASSERT_EQUAL_UINT16(2u, d.rx_len_errors);
    TEST_ASSERT_EQUAL_UINT16(3u, d.rx_crc_errors);
    TEST_ASSERT_EQUAL_UINT16(4u, d.rx_unexpected);
    TEST_ASSERT_EQUAL_UINT16(5u, d.rx_overflow);
    TEST_ASSERT_EQUAL_UINT16(6u, d.tx_dropped);
    TEST_ASSERT_EQUAL_UINT16(8u, d.cmd_dropped_init);
    TEST_ASSERT_EQUAL_UINT16(9u, d.cmd_duplicates);
    TEST_ASSERT_EQUAL_UINT16(10u, d.temp_clamped);
    TEST_ASSERT_EQUAL_UINT16(11u, d.temp_rejected);
    TEST_ASSERT_EQUAL_UINT32(999u, d.max_loop_cycles);
    TEST_ASSERT_EQUAL_UINT32(105u, d.max_task_cycles[5]);
    TEST_ASSERT_EQUAL_UINT16(7u, d.overruns);
    TEST_ASSERT_EQUAL_UINT16(12u, d.uart_ring_dropped); /* bsp の値は rx_overflow と別の項目（#45） */
    TEST_ASSERT_EQUAL_UINT16(13u, d.uart_errors);
    TEST_ASSERT_EQUAL_UINT16(1400u, d.stack_peak);
}

static void test_counters_saturate(void)
{
    uint16_t c = UINT16_MAX - 1u;
    sat_inc_u16(&c);
    TEST_ASSERT_EQUAL_UINT16(UINT16_MAX, c);
    sat_inc_u16(&c);
    TEST_ASSERT_EQUAL_UINT16(UINT16_MAX, c); /* 一周させない */

    link_counters_t lc = {UINT16_MAX, UINT16_MAX, UINT16_MAX, UINT16_MAX, UINT16_MAX, UINT16_MAX};
    sched_task_t tasks[1] = {{NULL, 1u, 0u, false, UINT32_MAX}};
    sched_t s = {.tasks = tasks, .count = 1u, .tick = NULL, .overruns = UINT16_MAX, .max_loop_cycles = UINT32_MAX};
    diag_sources_t src = {RESET_POWER_ON, UINT16_MAX, &lc, &s, UINT16_MAX, UINT16_MAX, UINT16_MAX, UINT16_MAX, {0u, 0u, 0u}, 1u};
    diag_t d;
    diag_collect(&d, &src);
    TEST_ASSERT_EQUAL_UINT16(UINT16_MAX, d.rx_crc_errors);
    TEST_ASSERT_EQUAL_UINT16(UINT16_MAX, d.overruns);
    TEST_ASSERT_EQUAL_UINT32(UINT32_MAX, d.max_task_cycles[0]);
    TEST_ASSERT_EQUAL_UINT32(0u, d.max_task_cycles[1]); /* 表にない行は 0 */
}

static void test_next_reset_count_saturates(void)
{
    TEST_ASSERT_EQUAL_UINT16(1u, diag_next_reset_count(0u));
    TEST_ASSERT_EQUAL_UINT16(UINT16_MAX, diag_next_reset_count(UINT16_MAX - 1u));
    TEST_ASSERT_EQUAL_UINT16(UINT16_MAX, diag_next_reset_count(UINT16_MAX));
}

static uint16_t loop_us(uint32_t cycles, uint32_t per_us)
{
    link_counters_t lc = {0};
    sched_t s = {.tasks = NULL, .count = 0u, .tick = NULL, .overruns = 0u, .max_loop_cycles = cycles};
    diag_sources_t src = {.link = &lc, .sched = &s, .cycles_per_us = per_us};
    diag_t d;
    diag_collect(&d, &src);
    return d.max_loop_us;
}

static void test_max_loop_us_conversion(void)
{
    TEST_ASSERT_EQUAL_UINT16(0u, loop_us(83u, 84u));
    TEST_ASSERT_EQUAL_UINT16(1u, loop_us(84u, 84u));       /* ターゲット 84MHz */
    TEST_ASSERT_EQUAL_UINT16(850u, loop_us(71400u, 84u));
    TEST_ASSERT_EQUAL_UINT16(850u, loop_us(850999u, 1000u)); /* ホスト版（ns） */
    TEST_ASSERT_EQUAL_UINT16(65535u, loop_us(65535u * 84u, 84u));
    TEST_ASSERT_EQUAL_UINT16(65535u, loop_us(65536u * 84u, 84u)); /* 飽和 */
    TEST_ASSERT_EQUAL_UINT16(65535u, loop_us(UINT32_MAX, 1000u));
    TEST_ASSERT_EQUAL_UINT16(65535u, loop_us(1u, 0u)); /* 係数 0 でも割らない */
}

static void test_make_diag_frame(void)
{
    diag_t d = {.reset_reason = RESET_WATCHDOG, .reset_count = 12u, .rx_cobs_errors = 1u, .rx_len_errors = 20u,
                .rx_crc_errors = 4u, .rx_unexpected = 300u, .rx_overflow = 4000u, .max_loop_us = 850u, .overruns = 7u,
                .uart_ring_dropped = 9000u, .uart_errors = 9001u, .tx_dropped = 9002u};
    link_diag_t f;
    diag_make(&d, 2600u, &f);
    TEST_ASSERT_EQUAL_UINT32(2600u, f.uptime_ms);
    TEST_ASSERT_EQUAL_UINT8(3u, f.reset_reason);
    TEST_ASSERT_EQUAL_UINT16(12u, f.reset_count);
    TEST_ASSERT_EQUAL_UINT16(4u, f.rx_crc_errors);
    TEST_ASSERT_EQUAL_UINT16(4321u, f.rx_frame_errors); /* bsp の値は入らない（#57） */
    TEST_ASSERT_EQUAL_UINT16(850u, f.max_loop_us);
    TEST_ASSERT_EQUAL_UINT16(7u, f.overruns);
}

static void test_rx_frame_errors_saturates(void)
{
    diag_t d = {.rx_cobs_errors = 65000u, .rx_len_errors = 500u, .rx_unexpected = 35u, .rx_overflow = 0u};
    link_diag_t f;
    diag_make(&d, 0u, &f);
    TEST_ASSERT_EQUAL_UINT16(65535u, f.rx_frame_errors);
    d.rx_overflow = 1u; /* 超えても一周しない */
    diag_make(&d, 0u, &f);
    TEST_ASSERT_EQUAL_UINT16(65535u, f.rx_frame_errors);
    d = (diag_t){.rx_cobs_errors = 65535u, .rx_len_errors = 65535u, .rx_unexpected = 65535u, .rx_overflow = 65535u};
    diag_make(&d, 0u, &f);
    TEST_ASSERT_EQUAL_UINT16(65535u, f.rx_frame_errors);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_collect_copies_all);
    RUN_TEST(test_counters_saturate);
    RUN_TEST(test_max_loop_us_conversion);
    RUN_TEST(test_make_diag_frame);
    RUN_TEST(test_rx_frame_errors_saturates);
    RUN_TEST(test_next_reset_count_saturates);
    return UNITY_END();
}
