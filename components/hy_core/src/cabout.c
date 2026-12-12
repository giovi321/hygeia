#include "hy/cabout.h"

static const char *const OUTCOME_STR[HY_CABOUT_COUNT] = {
    "", "chimed", "lit", "chimed_lit", "clock_invalid", "not_due", "no_switch", "cooldown", "screen_in_use",
    "silent_sound_off", "silent_dnd", "silent_quiet", "speaker_failed",
};

const char *hy_cab_outcome_str(hy_cab_outcome_t o)
{
    return (unsigned)o < HY_CABOUT_COUNT ? OUTCOME_STR[o] : "";
}

const char *hy_cab_trigger_str(hy_cab_trigger_t t)
{
    return t == HY_CABTRIG_MATCH ? "match" : t == HY_CABTRIG_MOVEMENT ? "movement" : "";
}

hy_cab_outcome_t hy_cab_outcome_react(bool chime, hy_chime_res_t cr, bool light)
{
    if (!chime && !light) return HY_CABOUT_NO_SWITCH;
    if (!chime) return HY_CABOUT_LIT;
    if (light && cr == HY_CHIME_PLAYED) return HY_CABOUT_CHIMED_LIT;
    switch (cr) {
    case HY_CHIME_PLAYED: return HY_CABOUT_CHIMED;
    case HY_CHIME_SOUND_OFF: return HY_CABOUT_SILENT_SOUND_OFF;
    case HY_CHIME_DND: return HY_CABOUT_SILENT_DND;
    case HY_CHIME_QUIET: return HY_CABOUT_SILENT_QUIET;
    default: return HY_CABOUT_SPEAKER_FAILED;
    }
}
