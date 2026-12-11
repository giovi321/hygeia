#ifndef HY_CABOUT_H
#define HY_CABOUT_H

#include <stdbool.h>

/* The outcome of one Cabinet open reaction attempt: a recognised opening (a Taught match, or any movement in Any
   mode) that the runner or the UI then acted on or declined. Shown on the Cabinet open page, in GET /api/cabinet and
   in the samples CSV. The strings are part of the web API: never rename, only append. */
typedef enum {
    HY_CABOUT_NONE = 0,          /* "": no attempt (a capture that did not match, a test capture, a teach take) */
    HY_CABOUT_CHIMED,            /* "chimed": the chime played, the light is off or was not asked for */
    HY_CABOUT_LIT,               /* "lit": the screen was woken; the chime was off or silent for any reason */
    HY_CABOUT_CHIMED_LIT,        /* "chimed_lit": the chime played and the screen was woken */
    HY_CABOUT_CLOCK_INVALID,     /* "clock_invalid": the clock was not valid, so no dose can be due */
    HY_CABOUT_NOT_DUE,           /* "not_due": no dose wanted attention yet (or none at all) */
    HY_CABOUT_NO_SWITCH,         /* "no_switch": both Chime and Light are off */
    HY_CABOUT_COOLDOWN,          /* "cooldown": a reaction came in the last 2 minutes */
    HY_CABOUT_SCREEN_IN_USE,     /* "screen_in_use": the screen was on and in use, so nothing was done */
    HY_CABOUT_SILENT_SOUND_OFF,  /* "silent_sound_off": chime only, and Sound is off */
    HY_CABOUT_SILENT_DND,        /* "silent_dnd": chime only, and Do not disturb is on */
    HY_CABOUT_SILENT_QUIET,      /* "silent_quiet": chime only, and it is inside the quiet hours */
    HY_CABOUT_SPEAKER_FAILED,    /* "speaker_failed": chime only, and the speaker is unavailable */
    HY_CABOUT_COUNT
} hy_cab_outcome_t;

/* What started the reaction attempt. */
typedef enum { HY_CABTRIG_NONE = 0, HY_CABTRIG_MATCH, HY_CABTRIG_MOVEMENT } hy_cab_trigger_t;

/* What one chime request did (hy_sched_chime_once_res). */
typedef enum {
    HY_CHIME_PLAYED = 0,
    HY_CHIME_SOUND_OFF,
    HY_CHIME_DND,
    HY_CHIME_QUIET,
    HY_CHIME_SPEAKER_FAILED      /* not silenced, but the speaker failed; the play was still attempted */
} hy_chime_res_t;

/* The stable string of an outcome ("" for NONE and for a value out of range) and of a trigger ("match",
   "movement"; "" for NONE). Never NULL. */
const char *hy_cab_outcome_str(hy_cab_outcome_t o);
const char *hy_cab_trigger_str(hy_cab_trigger_t t);
/* The outcome of a reaction that went through. chime, light: the switches. cr: the result of the chime request,
   used only when chime is set. The outcome says what the owner could notice: with the light on the screen was
   woken, so the result is lit, or chimed_lit when the chime also played; a silent or failed chime is then not
   shown. With the light off the silent reasons show. Neither switch: NO_SWITCH. */
hy_cab_outcome_t hy_cab_outcome_react(bool chime, hy_chime_res_t cr, bool light);

#endif
