/**
 * @file upstream.h
 * @brief 上位（作品03）の監視。UNKNOWN／ALIVE／LOST の3状態（詳細設計書 第6章の表）。
 *
 * | 状態    | HEARTBEAT を受けた        | 最後の受信（未受信なら起動時刻）から10秒       |
 * | UNKNOWN | ALIVE。EVENT なし          | LOST。手動指定を解除し UPSTREAM_LOST          |
 * | ALIVE   | 時刻を更新                 | LOST。手動指定を解除し UPSTREAM_LOST          |
 * | LOST    | ALIVE。UPSTREAM_RESTORED   | 何もしない                                    |
 *
 * 手動指定の解除と EVENT の送信は呼び出し側が戻り値を見て行う。UPSTREAM_EV_RESTORED を受けた呼び出し側は、
 * UPSTREAM_LOST を新しいフレームで送り直してから UPSTREAM_RESTORED を送る（共通仕様 v0.2.6 #54）。
 * LOST の状態にいることが「断の間に LOST を送った」ことの記録になる。
 *
 * 上位の再起動の検知（共通仕様 v0.2.6 #57）：上位の HEARTBEAT の uptime_ms を覚えておき、前に受けた値より
 * 減ったら再起動とみなす。uptime_ms（u32）が約49.7日で一周したときの扱いは仕様に定めがなく、
 * 文のとおり「減った」として扱う（open-questions #67）。
 */
#ifndef SERVICE_UPSTREAM_H
#define SERVICE_UPSTREAM_H

#include <stdbool.h>
#include <stdint.h>

#define UPSTREAM_LOST_MS 10000U /**< HEARTBEAT がこの時間来なければ上位断 */

/** 上位の状態。 */
typedef enum { UPSTREAM_UNKNOWN, UPSTREAM_ALIVE, UPSTREAM_LOST } upstream_state_t;

/** 状態の変化で呼び出し側がすること。 */
typedef enum { UPSTREAM_EV_NONE, UPSTREAM_EV_LOST, UPSTREAM_EV_RESTORED } upstream_event_t;

/** 上位監視の状態。 */
typedef struct {
    upstream_state_t state; /**< いまの状態 */
    uint32_t last_ms; /**< 最後の受信（未受信なら起動時刻） */
    bool peer_uptime_known; /**< 上位の HEARTBEAT を一度でも受けたか */
    uint32_t peer_uptime_ms; /**< 最後に受けた上位の HEARTBEAT の uptime_ms */
} upstream_t;

/**
 * @brief 起動時に初期化する（UNKNOWN、起点は起動時刻）。
 * @param u      対象
 * @param now_ms 起動時刻
 */
void upstream_init(upstream_t *u, uint32_t now_ms);

/**
 * @brief HEARTBEAT を受けたときに呼ぶ。
 * @param u      対象
 * @param now_ms 受信時刻
 * @return LOST から戻ったときだけ UPSTREAM_EV_RESTORED
 */
upstream_event_t upstream_on_heartbeat(upstream_t *u, uint32_t now_ms);

/**
 * @brief 途絶を判定する（task_link が10ms ごとに呼ぶ）。
 * @param u      対象
 * @param now_ms 現在時刻
 * @return UNKNOWN・ALIVE で10秒たったら UPSTREAM_EV_LOST
 */
upstream_event_t upstream_tick(upstream_t *u, uint32_t now_ms);

/**
 * @brief 上位の HEARTBEAT の uptime_ms を記録し、上位が再起動したかを返す（共通仕様 v0.2.6 #57）。
 * @param u              対象
 * @param peer_uptime_ms 受けた HEARTBEAT の uptime_ms
 * @return 前に受けた値より減っていたら true（最初の1回は false）
 */
bool upstream_peer_restarted(upstream_t *u, uint32_t peer_uptime_ms);

/**
 * @brief いまの状態。
 * @param u 対象
 * @return 状態
 */
upstream_state_t upstream_state(const upstream_t *u);

#endif /* SERVICE_UPSTREAM_H */
