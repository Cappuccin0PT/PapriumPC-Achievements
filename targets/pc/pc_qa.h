/* SPDX-License-Identifier: GPL-3.0-or-later
 * Isolated travel and explicit simulated-prerequisite trials.
 * Never writes a normal save or awards an achievement. */
#ifndef PC_QA_H
#define PC_QA_H
#include <stddef.h>
#include <stdint.h>
enum {PC_QA_BOSSES, PC_QA_SECRETS, PC_QA_RECRUITS, PC_QA_FINAL_TRIALS, PC_QA_GROUP_COUNT};
enum {PC_QA_TRIAL_NONE, PC_QA_TRIAL_RONDO, PC_QA_TRIAL_ROYALE, PC_QA_TRIAL_FUNICULUS};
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
unsigned pc_qa_trial(unsigned destination);
/* Explicit simulated prerequisites, only in the isolated QA save. Rondo clears
 * the copied Arena bit and configures throne/mission records; the game must
 * still perform the ending and Arena unlock. Other trials never alter flags. */
int pc_qa_prepare_trial(uint8_t ram[65536],unsigned trial,int isolated);
/* Console RAM uses the runtime's word-swapped layout. Returns 1 for stage
 * loading, 2 for arrival, 3 for intermediate room/transition setup. Call only
 * at frame boundaries, then baseline
 * the observer. No injected input or awards. Ordinary destinations preserve
 * progress bits; the explicit Rondo fixture changes only QA prerequisites. */
int pc_qa_frame(PcQa *q,uint8_t ram[65536],int isolated);
#endif
