/**
 * @file sat.h
 * @brief 飽和カウンタ。診断値は一周させない（詳細設計書 第7章）。
 */
#ifndef LIB_SAT_H
#define LIB_SAT_H

#include <stdint.h>

/**
 * @brief u16 のカウンタを 0xFFFF で止めて1つ増やす。
 * @param c カウンタ
 */
static inline void sat_inc_u16(uint16_t *c)
{
    if (*c != UINT16_MAX) {
        (*c)++;
    }
}

/**
 * @brief u16 を 0xFFFF で止めて足す。
 * @param a 値
 * @param b 値
 * @return a + b（0xFFFF で飽和）
 */
static inline uint16_t sat_add_u16(uint16_t a, uint16_t b)
{
    uint32_t sum = (uint32_t)a + (uint32_t)b;
    return (sum > UINT16_MAX) ? (uint16_t)UINT16_MAX : (uint16_t)sum;
}

#endif /* LIB_SAT_H */
