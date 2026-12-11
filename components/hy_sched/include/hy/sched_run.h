#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"
#include "hy/api.h"
#include "hy/cabout.h"
#include "hy/sched.h"
#include "hy/summary.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Device-side scheduler runner. Everything here runs in the LVGL task: the evaluation uses static
 * buffers, and the actions it calls are single-threaded by contract. A reminder depends only on the RTC,
 * the store and the speaker, never on the network. The snapshot is rewritten by every evaluation: event
 * subscribers must not read it synchronously inside their callback (an evaluation publishes events).
 */

typedef struct {
    hy_sched_in_t in;                 /* meds, logs, snoozes, tz, last_change, now of the last evaluation */
    const hy_sched_t *sched;
    hy_sched_out_t out;
    bool tracking;
    bool flash;                       /* a chime was due but audio is unavailable: the UI flashes. Latched:
                                         stays set until hy_sched_take_flash() or until nothing is showing */
} hy_snapshot_t;

/* PSRAM log buffer of 4096 entries, event subscription (marks dirty). Call once, after the store,
 * actions and clock are up and before the UI starts. */
esp_err_t hy_sched_run_init(void);
/* LVGL task, every second. Evaluates when dirty, when the minute changed, when now >= next_wake, or when
   hy_clock_alarm_take() is true. Otherwise only returns. A clock step of more than 120 s from the monotonic
   timer without a hy_clock_set sync is not evaluated (a set in progress); after 5 such ticks it counts
   as a jump and tracking restarts.
   Untracked gaps: the first tracking start after boot, and each start after the clock was invalid, records
   the gap since the heartbeat (hy_gap_on_start) and writes a fresh one; a forward jump of HY_GAP_MIN_S or
   more records [pre, now) as JUMP. Each recorded gap publishes one HY_EV_UNTRACKED (hy_act_record_gap). */
void      hy_sched_run_tick(void);
const hy_snapshot_t *hy_sched_snapshot(void);
uint32_t  hy_sched_generation(void);  /* +1 per evaluation */
/* LVGL task: the tiles of GET /api/state, one per active medicine in store order, from the last evaluation (the
   snapshot) and the live medicines; at most max. Returns the count. */
size_t    hy_sched_tiles(hy_api_tile_t *out, size_t max);
/* LVGL task. The log of one medicine in [from, to) read through hy_store_port()->query_log into out (cap rows). When
   the window fills cap rows and entries follow, the older half of the window is dropped and the read repeats, so the
   newest entries are kept. Returns the count. */
size_t    hy_sched_log_window(uint32_t med_id, int64_t from, int64_t to, hy_log_t *out, size_t cap);
/* Rows of scratch that hy_sched_med_adherence needs (the window the History page reads). */
#define HY_SCHED_ADH_ROWS 512
/* LVGL task. The 30-day adherence of one active medicine as GET /api/history?days=30 computes it: the medicine's last
   32 days read through hy_sched_log_window into scratch, then hy_adherence from the local date 29 days before today.
   The History handler calls this function, so the two numbers cannot drift. false when the medicine is not active,
   tracking has not started or scratch_rows is below HY_SCHED_ADH_ROWS. */
bool      hy_sched_med_adherence(uint32_t med_id, hy_log_t *scratch, size_t scratch_rows, hy_adherence_t *out);
/* Returns the latched flash request and clears it (the UI calls it when it starts the flash). */
bool      hy_sched_take_flash(void);

/* The next hy_sched_run_tick evaluates (also after a zone set, which bumps no sync seq). */
void      hy_sched_run_invalidate(void);
/* next_wake of the last evaluation (epoch s), 0 when none or not tracking. Spinlock copy: any task. */
int64_t   hy_sched_run_next_wake(void);
/* Attention instant of the last evaluation (hy_sched_attention_from with count_snoozed true and the window
   cab_window_min from the settings), 0 when none or not tracking. Spinlock copy: any task. A settings change
   of cab_window_min calls hy_sched_run_invalidate. */
int64_t   hy_sched_run_attention_from(void);
/* LVGL task. One chime with the scheduler's gating (sound, do-not-disturb, quiet hours, audio flash); logs
   "chime silent (<reason>)" when it does not play. why names the caller, for the debug log only. Returns true when
   the chime was played, false when it was silenced (sound off, do not disturb, quiet hours) or the speaker is
   unavailable. */
bool      hy_sched_chime_once(const char *why);
/* hy_sched_chime_once with the reason: HY_CHIME_PLAYED, HY_CHIME_SOUND_OFF, HY_CHIME_DND, HY_CHIME_QUIET (silenced)
   or HY_CHIME_SPEAKER_FAILED (not silenced, the play is attempted; the UI flashes). */
hy_chime_res_t hy_sched_chime_once_res(const char *why);
/* Debug: duration of the log query in the last evaluation (us). */
uint32_t  hy_sched_run_query_us(void);

#ifdef __cplusplus
}
#endif
