#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "hy/battery.h"
#include "hy/gap.h"
#include "hy/lsstat.h"
#include "sdkconfig.h"

#ifdef __cplusplus
extern "C" {
#endif

/* batt: battery model; pmu_ok: false after a PMU read error, until the next good read;
 * irq_seen: every HY_PMU_* flag seen since boot (OR) */
typedef struct { hy_batt_t batt; bool pmu_ok; uint32_t irq_seen; } hy_power_state_t;

esp_err_t hy_power_init(void);                   /* after hy_board_init, hy_store_mount, hy_clock_init */
void      hy_power_start(void);                  /* after hy_ui_start: starts the task */
/* Snapshot copy under a spinlock; safe from any task. */
void      hy_power_state(hy_power_state_t *out);
/* Wake causes the power task posts to the UI. TOUCH: a touch woke the CPU from the sleep mode; KEY: the user key
 * (also when awake); TICK: the next_wake time or the RTC alarm, the UI runs its scheduler tick at once. */
typedef enum { HY_PWAKE_TOUCH = 0, HY_PWAKE_KEY, HY_PWAKE_TICK, HY_PWAKE_DOUBLE_TAP, HY_PWAKE_GUARD } hy_power_wake_t;
/* DOUBLE_TAP: the power task saw a double tap while the screen was OFF (LVGL paused, the setting "wake on single
 * tap" off). Both taps are over and LVGL never saw them, so no stroke needs to be swallowed. TOUCH is the
 * single-tap wake: the finger may still be down, the UI swallows the stroke that is under it. GUARD: another cause ended
 * the sleep mode while a touch was being judged: the same swallowing, without waking the screen. */
/* LVGL-task callbacks registered by the UI; each is called through lv_async_call. */
typedef struct { void (*battery)(uint32_t flags); void (*pwr_short)(void); void (*pwr_long)(void);
                 void (*usb)(bool in); void (*wake)(hy_power_wake_t cause); } hy_power_ui_t;
void      hy_power_set_ui(const hy_power_ui_t *ui);
/* The scheduler's next_wake (epoch s, 0 = none), read by the power task while asleep. hy_power does not depend on
 * hy_sched: app_main registers hy_sched_run_next_wake here. */
void      hy_power_set_next_wake_fn(int64_t (*fn)(void));
/* The setting "wake on single tap", read by the power task while asleep (any task may change it). Without a
 * function a touch wakes at once. With the setting off, a touch wakes the CPU only to judge it: the power task polls
 * the touch controller with LVGL still paused and the screen OFF, wakes on a double tap (hy_wake_gate) and
 * otherwise returns to light sleep. */
void      hy_power_set_wake_single_fn(bool (*fn)(void));
/* The setting "Double tap to wake", read by the power task (any task may change it). Without a function it is on.
 * Off: at each light-sleep entry the touch controller is held in reset and GPIO 11 stays out of the wake set (the
 * debug flag `pwrx touch` does the same), and while the sleep mode runs without light sleep (USB) a touch is
 * ignored. Touch works as usual while the screen is ON or DIM. */
void      hy_power_set_double_tap_wake_fn(bool (*fn)(void));

/* Sleep mode. The UI calls hy_power_screen_off(true) from the LVGL task, and only from there, when the screen state
 * is OFF (again after each tick while it stays OFF): LVGL pauses at the end of the current lv_timer_handler pass and,
 * without VBUS, light sleep is enabled with the touch, RTC and user key GPIO wakes. Each wake cause ends the sleep
 * mode and clears the request. hy_power_screen_off(false) when the state leaves OFF: returns with LVGL running. A
 * CPU-max PM lock is held whenever the sleep mode is not on. */
void      hy_power_screen_off(bool off);
void      hy_power_screen_state(uint8_t scr);    /* batlog scr column: 0 on, 1 dim, 2 off */
/* Any task, after hy_power_init. While held, the sleep mode is not entered and an active one ends at once (LVGL
 * resumes, no light sleep); the screen state is untouched. hy_net holds it while the radio is on. Counted:
 * hold(true) twice needs two releases. */
void      hy_power_net_hold(bool on);
/* Any task, after hy_power_init. Ends the sleep mode with cause W_MOTION (counted in sleepstat); no-op when it is
 * not on. The cabinet open reaction queues its UI work first, then calls this. */
void      hy_power_motion_wake(void);
void      hy_power_chime_on_battery(void);       /* sleepstat: a chime moment while on battery */
/* Heartbeat: NVS namespace "power", key "alive" (i64), key "clean" (u8). */
bool      hy_power_alive_load(hy_alive_t *out);
/* Serialised across tasks; while a power-off is in progress a write with clean = false is skipped. */
void      hy_power_alive_write(int64_t now, bool clean);
/* The power task's 60 s heartbeat runs only while on: the runner turns it on once tracking has started
 * (after its own first write) and off when the clock turns invalid, so a crash before that keeps the
 * previous record for the next boot's gap. Off at boot. */
void      hy_power_alive_enable(bool on);

/* LVGL task. Clean power-off: heartbeat clean = true (valid clock only, no later heartbeat may clear it), RTC alarm
 * off, display off, AXP2101 cut. Does not return when the cut works. If power is still on after 2 s it re-enables
 * heartbeats, turns the display back on, logs an error and returns: the caller shows the failure and restores
 * the brightness. */
void hy_power_off(void);
/* fakebatt is active (the readings are injected): a critical countdown must not really power off */
bool hy_power_fake_active(void);

#if CONFIG_HY_DEBUG_CONSOLE
void hy_power_debug_pmu(const char *args);       /* "" the registers, "rails" the AXP2101 rails (read only) */
void hy_power_debug_batt(const char *args);
void hy_power_debug_batlog(const char *args);    /* "" prints both files, "clear" deletes them */
void hy_power_debug_alive(const char *args);
void hy_power_debug_poweroff(const char *args);  /* heartbeat clean = true, then the AXP2101 power-off */
void hy_power_debug_pkey(const char *args);      /* short | long */
void hy_power_debug_fakebatt(const char *args);  /* <pct> [mv] [usb] | off; mv default 3300 + 9 * pct */
void hy_power_resume(void);                      /* any task: leaves the sleep mode so queued LVGL work runs */
void hy_power_sleep_stats(void);                 /* sleepstat: flags in force, entries, time asleep, wakes by cause, lsstat, PM locks */
/* `pwrx` (battery investigation, RAM only, every flag off at boot):
   pwrx                          the flags and lsstat
   pwrx <flag> on|off            flag: touch, nonet, panel, wakers, lsvbus, gesture
   pwrx off                      every flag off
   pwrx mv [clear]               the ring of 60 s battery readings (RTC memory), or clear it
   pwrx deepsleep <s> [delay_s]  measurement run: after delay_s (0..600, default 0) the panel, touch, amplifier and IMU
                                 go to their lowest state and the chip enters deep sleep for <s> seconds (1..86400);
                                 wakes on the timer, the RTC INT (GPIO 13) or the user key (GPIO 18) with a full boot.
                                 Writes nothing to NVS or the store. Does not return */
void hy_power_debug_pwrx(const char *args);
/* The flag is on. A flag changes behaviour only when it is on; with none on, nothing differs from the release. */
bool hy_power_px(int flag);
/* lsstat: a task loop while a light-sleep mode is on. who: HY_LS_T_NET or HY_LS_T_CONSOLE (the power task counts itself) */
enum { HY_LS_T_NET = 1, HY_LS_T_CONSOLE = 2 };
void hy_power_ls_loop(int who);
#endif

#ifdef __cplusplus
}
#endif
