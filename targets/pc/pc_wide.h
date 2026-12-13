/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef PC_WIDE_H
#define PC_WIDE_H
#include "pc_frame.h"
/* Supported-image source-map view. RAM and workspace use native host words.
 * No game memory, firmware register, bus cursor or save is written. */
int pc_wide_prepare(PrWideMap *out,const uint8_t ram[65536],const uint8_t *workspace,uint32_t bytes);
#endif
