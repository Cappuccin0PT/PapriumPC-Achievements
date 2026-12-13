/* SPDX-License-Identifier: GPL-3.0-or-later
 * Isolated assisted-test travel. Never writes a save or awards an achievement. */
#ifndef PC_QA_H
#define PC_QA_H
#include <stddef.h>
#include <stdint.h>
enum {PC_QA_BOSSES, PC_QA_SECRETS, PC_QA_RECRUITS};
typedef struct PcQaDestination {
    const char *name, *hint;
    unsigned group, stage, section;
    uint32_t scene;
} PcQaDestination;
typedef struct PcQa {
    unsigned active, phase, frames, age, destination, difficulty;
    char status[240];
} PcQa;
const PcQaDestination *pc_qa_destinations(size_t *count);
void pc_qa_init(PcQa *q);
int pc_qa_request(PcQa *q,unsigned destination,unsigned difficulty,int isolated);
/* Console RAM uses the runtime's word-swapped layout. Returns 1 for stage
 * loading, 2 for arrival, 3 for intermediate room/transition setup. Call only
 * at frame boundaries, then baseline
 * the observer. No injected pad input or achievement/progress bits. */
int pc_qa_frame(PcQa *q,uint8_t ram[65536],int isolated);
#endif
