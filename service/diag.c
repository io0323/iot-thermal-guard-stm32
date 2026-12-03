#include "diag.h"

#include <stdint.h>

#include "link_frame.h"
#include "sat.h"

/* サイクル数 → µs。0xFFFF で飽和（#58） */
static uint16_t cycles_to_us(uint32_t cycles, uint32_t per_us)
{
    if (per_us == 0U) {
        return (uint16_t)UINT16_MAX;
    }
    uint32_t us = cycles / per_us;
    return (us > UINT16_MAX) ? (uint16_t)UINT16_MAX : (uint16_t)us;
}

void diag_collect(diag_t *out, const diag_sources_t *src)
{
    *out = (diag_t){0};
    out->reset_reason = (uint8_t)src->reset_reason;
    out->reset_count = src->reset_count;
    out->rx_cobs_errors = src->link->rx_cobs_errors;
    out->rx_len_errors = src->link->rx_len_errors;
    out->rx_crc_errors = src->link->rx_crc_errors;
    out->rx_unexpected = src->link->rx_unexpected;
    out->rx_overflow = src->link->rx_overflow;
    out->tx_dropped = src->link->tx_dropped;
    out->cmd_dropped_init = src->cmd_dropped_init;
    out->cmd_duplicates = src->cmd_duplicates;
    out->temp_clamped = src->temp_clamped;
    out->temp_rejected = src->temp_rejected;
    out->max_loop_cycles = src->sched->max_loop_cycles;
    out->max_loop_us = cycles_to_us(src->sched->max_loop_cycles, src->cycles_per_us);
    for (size_t i = 0; (i < DIAG_TASK_COUNT) && (i < src->sched->count); i++) {
        out->max_task_cycles[i] = src->sched->tasks[i].max_cycles;
    }
    out->overruns = src->sched->overruns;
    out->uart_ring_dropped = src->bsp.uart_ring_dropped;
    out->uart_errors = src->bsp.uart_errors;
    out->stack_peak = src->bsp.stack_peak;
}

void diag_make(const diag_t *d, uint32_t uptime_ms, link_diag_t *out)
{
    out->uptime_ms = uptime_ms;
    out->reset_reason = d->reset_reason;
    out->reset_count = d->reset_count;
    out->rx_crc_errors = d->rx_crc_errors;
    /* COBS・長さ・種別・受信あふれの合計。bsp の uart_ring_dropped・uart_errors は入れない（#57） */
    out->rx_frame_errors = sat_add_u16(sat_add_u16(d->rx_cobs_errors, d->rx_len_errors), sat_add_u16(d->rx_unexpected, d->rx_overflow));
    out->max_loop_us = d->max_loop_us;
    out->overruns = d->overruns;
}

uint16_t diag_next_reset_count(uint16_t count)
{
    uint16_t c = count;
    sat_inc_u16(&c);
    return c;
}
