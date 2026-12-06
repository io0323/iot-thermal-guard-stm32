/* upstream：3状態の全遷移、起動から10秒、最初の HEARTBEAT で RESTORED を出さない、上位の再起動の検知（v0.2.6 #57） */
#include "unity.h"
#include "upstream.h"

static upstream_t U;

void setUp(void)
{
    upstream_init(&U, 1000u);
}
void tearDown(void) {}

static void test_starts_unknown(void)
{
    TEST_ASSERT_EQUAL(UPSTREAM_UNKNOWN, upstream_state(&U));
}

static void test_unknown_heartbeat_to_alive_without_event(void)
{
    TEST_ASSERT_EQUAL(UPSTREAM_EV_NONE, upstream_on_heartbeat(&U, 1500u));
    TEST_ASSERT_EQUAL(UPSTREAM_ALIVE, upstream_state(&U));
}

static void test_unknown_lost_10s_after_boot(void)
{
    TEST_ASSERT_EQUAL(UPSTREAM_EV_NONE, upstream_tick(&U, 1000u + 9999u));
    TEST_ASSERT_EQUAL(UPSTREAM_UNKNOWN, upstream_state(&U));
    TEST_ASSERT_EQUAL(UPSTREAM_EV_LOST, upstream_tick(&U, 1000u + 10000u));
    TEST_ASSERT_EQUAL(UPSTREAM_LOST, upstream_state(&U));
}

static void test_alive_updates_time(void)
{
    (void)upstream_on_heartbeat(&U, 2000u);
    TEST_ASSERT_EQUAL(UPSTREAM_EV_NONE, upstream_on_heartbeat(&U, 9000u));
    TEST_ASSERT_EQUAL(UPSTREAM_EV_NONE, upstream_tick(&U, 18999u));
    TEST_ASSERT_EQUAL(UPSTREAM_ALIVE, upstream_state(&U));
    TEST_ASSERT_EQUAL(UPSTREAM_EV_LOST, upstream_tick(&U, 19000u));
}

static void test_lost_tick_does_nothing(void)
{
    (void)upstream_tick(&U, 11000u);
    TEST_ASSERT_EQUAL(UPSTREAM_EV_NONE, upstream_tick(&U, 12000u));
    TEST_ASSERT_EQUAL(UPSTREAM_EV_NONE, upstream_tick(&U, 50000u));
    TEST_ASSERT_EQUAL(UPSTREAM_LOST, upstream_state(&U));
}

static void test_lost_heartbeat_restored(void)
{
    (void)upstream_on_heartbeat(&U, 2000u);
    TEST_ASSERT_EQUAL(UPSTREAM_EV_LOST, upstream_tick(&U, 12000u));
    TEST_ASSERT_EQUAL(UPSTREAM_EV_RESTORED, upstream_on_heartbeat(&U, 15000u));
    TEST_ASSERT_EQUAL(UPSTREAM_ALIVE, upstream_state(&U));
    /* 戻った時刻から改めて10秒 */
    TEST_ASSERT_EQUAL(UPSTREAM_EV_NONE, upstream_tick(&U, 24999u));
    TEST_ASSERT_EQUAL(UPSTREAM_EV_LOST, upstream_tick(&U, 25000u));
}

static void test_wraps_uptime(void)
{
    upstream_init(&U, 0xFFFFF000u);
    TEST_ASSERT_EQUAL(UPSTREAM_EV_NONE, upstream_tick(&U, 0x00000100u)); /* 一周をまたいで約4.3秒 */
    TEST_ASSERT_EQUAL(UPSTREAM_EV_LOST, upstream_tick(&U, 0xFFFFF000u + 10000u));
}

/* 上位の HEARTBEAT の uptime_ms が前に受けた値より減ったら再起動（共通仕様 v0.2.6 #57） */
static void test_peer_restart_when_uptime_decreases(void)
{
    TEST_ASSERT_FALSE(upstream_peer_restarted(&U, 50000u)); /* 最初の1回は比べる相手がない */
    TEST_ASSERT_FALSE(upstream_peer_restarted(&U, 51000u));
    TEST_ASSERT_FALSE(upstream_peer_restarted(&U, 51000u)); /* 同じ値は減っていない */
    TEST_ASSERT_TRUE(upstream_peer_restarted(&U, 120u));
    TEST_ASSERT_FALSE(upstream_peer_restarted(&U, 1120u)); /* 再起動後の値と比べる */
    TEST_ASSERT_TRUE(upstream_peer_restarted(&U, 0u));
}

/* 断（LOST）をはさんでも、前に受けた値を覚えている */
static void test_peer_restart_across_lost(void)
{
    (void)upstream_peer_restarted(&U, 90000u);
    (void)upstream_on_heartbeat(&U, 2000u);
    TEST_ASSERT_EQUAL(UPSTREAM_EV_LOST, upstream_tick(&U, 12000u));
    TEST_ASSERT_TRUE(upstream_peer_restarted(&U, 300u));
    TEST_ASSERT_EQUAL(UPSTREAM_EV_RESTORED, upstream_on_heartbeat(&U, 15000u));
}

/* uptime_ms の一周は仕様に定めがなく、文のとおり「減った」として扱う（open-questions #67 が決まるまで） */
static void test_peer_uptime_wrap_counts_as_decrease(void)
{
    (void)upstream_peer_restarted(&U, 0xFFFFFC18u);
    TEST_ASSERT_TRUE(upstream_peer_restarted(&U, 0x00000010u));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_starts_unknown);
    RUN_TEST(test_unknown_heartbeat_to_alive_without_event);
    RUN_TEST(test_unknown_lost_10s_after_boot);
    RUN_TEST(test_alive_updates_time);
    RUN_TEST(test_lost_tick_does_nothing);
    RUN_TEST(test_lost_heartbeat_restored);
    RUN_TEST(test_wraps_uptime);
    RUN_TEST(test_peer_restart_when_uptime_decreases);
    RUN_TEST(test_peer_restart_across_lost);
    RUN_TEST(test_peer_uptime_wrap_counts_as_decrease);
    return UNITY_END();
}
