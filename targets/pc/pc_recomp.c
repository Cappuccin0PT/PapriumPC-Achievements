/* SPDX-License-Identifier: GPL-3.0-or-later
 * Game-specific RecompAchievements adapter by Cappuccin0PT.
 * This ALPHA never reports Ranked results: gameplay detectors remain unverified.
 * No account, password or server access; the SDK uses the launcher's local pipe.
 */
#include "pc_recomp.h"
#include "../../third_party/recomp-achievements/sdk/include/rl_achievements.h"
#include <string.h>

static PcAchievements *profile;
static unsigned char live[PC_ACH_MAX_RECORDS];
static int assisted;

static void live_event(const PcAchievementDef *def, void *unused)
{
    (void)unused;
    if (profile && def >= profile->defs && def < profile->defs + profile->def_count) {
        size_t n = (size_t)(def - profile->defs);
        if (n < PC_ACH_MAX_RECORDS && !live[n]) {
            live[n] = 1;
            rl_ach_event(def->event);
        }
    }
}

void pc_recomp_start(PcAchievements *p, int loaded_save)
{
    size_t i;
    profile = p;
    assisted = 0;
    memset(live, 0, sizeof(live));
    rl_ach_set_info("papriumpc-achievements", "0.7.9-alpha");
    rl_ach_init("", NULL, NULL);
    rl_ach_casual("experimental_detectors");
    if (loaded_save) rl_ach_save_loaded();
    for (i = 0; p && i < p->def_count; ++i) {
        const PcAchievementRecord *r = pc_achievements_find(p, p->defs[i].id);
        if (p->defs[i].enabled && r && r->unlocked_at) rl_ach_event_earlier(p->defs[i].event);
    }
    if (p) p->live_event = live_event;
}
void pc_recomp_frame(void) { rl_ach_frame(); }
void pc_recomp_assisted(void)
{
    if (!assisted) { assisted = 1; rl_ach_casual("cheats_or_debug"); }
}
int pc_recomp_quiet(void) { return rl_ach_connected() && rl_ach_quiet_toasts(); }
void pc_recomp_teleport(void)
{
    /* A new isolated trial may re-earn an event. Never grant one here. */
    memset(live,0,sizeof(live));
    rl_ach_casual("qa_teleport");
}
void pc_recomp_simulated_prerequisites(void)
{
    rl_ach_casual("qa_simulated_prerequisites");
}
void pc_recomp_shutdown(void)
{
    if (profile) profile->live_event = NULL;
    profile = NULL;
    rl_ach_shutdown();
}
