/**
 * @file version.h
 * @brief ファームウェアの版。STATE の fw_version（上位バイト＝メジャー、下位バイト＝マイナー）。
 *
 * open-questions #62 の決定（2026-12-03）：0x0002（"0.2"）。版の値はここ1か所にだけ置く。
 */
#ifndef CONFIG_VERSION_H
#define CONFIG_VERSION_H

#define FW_VERSION 0x0002u

#endif /* CONFIG_VERSION_H */
