# Hardware notes

Observed on the Waveshare ESP32-S3-Touch-AMOLED-2.16 with the registry BSP (waveshare/esp32_s3_touch_amoled_2_16 2.0.1), 2026-10-28, from the serial log only.

## Panel init

- CO5300 over QSPI, driver espressif/esp_lcd_co5300 2.2.0, initialised by the BSP function `bsp_display_new()`
- The panel driver logs three warnings (commands 3Ah, 36h, 29h overwritten by the external init sequence); expected with the BSP init table
- Panel creation and init take about 1.3 s after boot (log 0.6 s to 1.9 s)
- Registry BSP path was sufficient: full 480-wide flushes, even-aligned, no custom init sequence needed
- Brightness and LVGL flushes share one SPI device. Two tasks acquiring it at once can leave one waiting for ever: one boot (2026-11-07) stopped after the splash with the main task blocked in its brightness write while the LVGL task sent the first frame; no watchdog line, the LVGL task kept reading touches. A brightness write from outside the LVGL task now takes the LVGL lock first (recursive, 1 s, a warning and a send without it on timeout). 12 resets after the change all booted

## Resolution and flush areas

- LVGL display 480x480, RGB565
- Flush areas seen: x=0..479, y in steps of 48 (480x48), including the full-screen redraw after `lv_obj_clean`
- None logged: no odd-size or misaligned flush appeared in the serial log during the observed runs (the 2-pixel rounder is re-implemented in `board.c`, because the BSP display start function is bypassed)
- Partial flushes narrower than the screen can be taller than 48 rows (210 px wide: 108 rows), because LVGL fits rows into the same 46080-byte buffer; the flush log flags only misalignment or more than 480 x 48 pixels
- Display, verified by hand on firmware 9c7539e: all four 40 px corner squares fully visible, no offset or tearing

## Rounded glass corners

The glass hides a rounded area in each corner of the 480 x 480 panel. The radius is not documented and was not measured.

- Design estimate: 70 px, the constant `HY_CORNER_R` in `components/hy_ui/src/ui_internal.h`. Layouts keep everything that must be read or touched inside a circle of that radius centred 70 px in from each corner
- Basis (to be confirmed): on 94b19a0 the outer bottom keys of the text keyboard (key edge 6 px from the side, bottom 8 px above the screen edge, 12 px rounding) were reported half cut. Geometry says those keys start losing pixels at a radius of about 35 px and lose 4 to 8 % of their area at 50 to 60 px, so the reported cut points to the upper end of the 40 to 60 px first guess or above. Nothing else was reported clipped; the top bar clock and the Set buttons of Time zone and Set the time would start to lose pixels at about 70 to 72 px
- The corner-square check above ("all four 40 px corner squares fully visible") does not fit these figures: a rounded corner of 50 px would hide about a third of such a square, its outer corner first. That check was looser than its wording
- To confirm: `boardtest` draws, in every corner, quarter circles of radius 50, 60, 70, 80, 90 and 100 px (colours listed in the centre label). The glass radius is the smallest one whose arc shows whole, its middle included. Set `HY_CORNER_R` to that value or above

## Buffers

- 2 draw buffers of 48 lines x 480 px x 2 bytes = 46080 bytes each, internal DMA-capable RAM, no PSRAM
- Internal DMA RAM used by display registration: 94952 bytes
- Heap after init: internal 195659 bytes, DMA-capable 187871 bytes, PSRAM 8384508 bytes
- The BSP display start function hardcodes 50-line PSRAM buffers, so `hy_board_init` registers the display with esp_lvgl_adapter itself
- The BSP lock wrapper `bsp_display_lock()` returns the esp_err_t as a bool, so ESP_OK reads as false; `hy_board_lock` calls `esp_lv_adapter_lock` directly

## Touch

- CST9217 driver reports chip type 0x9220, resolution 480x480, project ID 0x542F
- Interrupt mode enabled, single-point input

## I2C devices found

Bus SDA 15, SCL 14, 7-bit addresses found by probing 0x08 to 0x77: 0x18, 0x34, 0x40, 0x51, 0x5a, 0x6b

- 0x18 matches the ES8311 codec
- 0x34 matches the AXP2101 PMU
- 0x51 matches the PCF85063 RTC
- 0x5a matches the CST9217 touch controller
- 0x6b matches the QMI8658 IMU
- 0x40 matches the ES7210 mic ADC

The device-to-address mapping is inferred from the usual addresses of these parts, not read from the chips.

## Serial console

- COM7 is the ESP32-S3 USB Serial/JTAG port; the console is set to it as primary (`CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=y`) so that typed lines reach the firmware. With the UART primary and USB Serial/JTAG secondary, input was not received

## Touch orientation

Verified on firmware 9c7539e: no axis swap or mirror. The BSP default `swap_xy=1, mirror_x=0, mirror_y=1` is used unchanged, and the logged touches match the corners: TL x=33 y=28, TR x=466 y=29, BL x=24 y=460, BR x=460 y=466.

The first two touch attempts in one session logged no touches at all; this is unexplained and was not reproduced.

## Power-on source

- AXP2101 at 0x34 confirmed: register 0x03 reads 0x4A, the chip id in XPowersLib (`AXP2101Constants.h`, commit d6997586e68f65afd51baa775903df930db39821)
- PWRON status register 0x20, bits: 0 PWRON key low, 1 IRQ pin low, 2 VBUS insert, 3 battery above 3.3 V when charged, 4 battery insert, 5 EN mode. Power-off: set bit 0 of register 0x10. XPowersLib has no call that clears the status, so the latch is not cleared
- Log evidence on COM7 (USB connected, 2026-10-28), log-only build then enforcing build:
  - after `idf.py -p COM7 flash`: `pwron_status=0x04 reset_reason=11 (other)`
  - after a readlog.py RTS reset: `rst:0x15 (USB_UART_CHIP_RESET)`, `pwron_status=0x04 reset_reason=11 (other)`
  - the VBUS-insert bit stays latched across chip resets; flash and RTS resets report ESP_RST_USB (11), not power-on, so they keep running
- Decision: enforcement is unconditional. Only `ESP_RST_POWERON` is gated; everything else keeps running. The gate fails open: a power-on reset with no known source bit (R22), or with EN mode (bit 5) set (R24), boots; a chip-id register (0x03) other than 0x4A skips the gate and writes nothing to 0x10

Verified by hand on firmware 9c7539e:

- Battery connected, after a PWR long-press off: unplugging and replugging USB leaves the screen dark and the charge LED shows charging
- A PWR press boots with `pwron_status=0x01`, `reset_reason=1` (power-on); the gate allows
- USB only, no battery: plugging in leaves the screen dark; PWR boots with `0x01`
- The BOOT bypass is not tested on hardware
- One earlier accidental USB replug came up running with no boot log captured; it was not reproduced in later replugs

### Recovery

- GPIO 0 is a strapping pin: holding BOOT through the reset (while plugging in or pressing PWR) enters ROM download mode instead of running the app
- Bypass: press BOOT right after pressing PWR or plugging in (after the reset) and hold it until the log shows `gate bypassed (BOOT held)`
- Reflash a device that keeps powering off: hold BOOT before the reset (while connecting USB) to enter ROM download mode

## RTC

Verified on the board from the serial log, 2026-10-28.

- PCF85063 at 0x51 on the shared bus; register layout taken from the SensorLib driver (see `components/hy_clock/src/pcf85063.c`): CTRL1 0x00, time registers 0x04..0x0A in BCD, seconds bit 7 = oscillator-stop (OS) flag, year 00..99 read as 2000 + yy, no century bit
- First boot after the earlier firmware: raw `a0 56 00 01 06 01 00`, OS flag set, decoded 2000-01-01; the firmware reported the clock invalid
- `time <epoch> [posix_tz]` wrote the RTC; read back 1 to 2 s later with the OS flag clear, weekday register 3 for Wednesday 2026-10-28
- After an RTS reset (power stays on) the RTC kept running and the firmware reported the clock valid with the correct UTC time; the TZ stored in NVS (namespace "clock", key "tz") was also restored
- A time before the build epoch is rejected by `time` (ESP_ERR_INVALID_ARG)
- Time is kept over a USB power cycle (`osc_stopped=0`, valid)
- RTC kept time over 74 s with USB unplugged and the battery connected, device off (`osc_stopped=0` afterwards)
- Not tested: time kept with no battery and no USB. Whether the board has a backup supply for the PCF85063 is unknown; the firmware's "Set the time" flow covers the case where it does not

- System time in light sleep (2026-12-08, f1e1718 after 9.4 days up): the system time was 7596 s behind the PC while the PCF85063 was 40 s behind (set by hand on 2026-12-03, so up to a minute of that is the manual set). Awake on USB the offset did not move over 5 minutes. The loss comes from light sleep: about 15,200 s lost against 37,063 s spent in light sleep since boot, about 40%. The firmware now checks the system time against the RTC every 10 s (`hy_clock_rtc_check`) and steps it when it is more than 1.5 s off; `clock` prints the number of steps and their total

## RTC alarm

Verified on the board, 2026-10-28 (serial) and 2026-10-29 (by hand, build 5867131).

- The PCF85063 interrupt is on GPIO 13 (input, pull-up, falling edge); the ISR only sets a flag, `hy_clock_alarm_take` reads it
- `alarm 20`: fired 19.5 s after the command, at exactly set time + 20 s, through the hardware interrupt
- A target at or before now + 2 s is not armed: the chip is disarmed and a software due-now flag is raised, so the next take returns true (`alarm 1` fired 0.12 s later)
- One-shot contract: `hy_clock_alarm_take` disarms the chip (AIE and AF cleared) and resets the programmed value; the scheduler calls `hy_clock_alarm_set` after every evaluation to re-arm. Board check: alarm set at 19232 ms, the scheduler re-armed ("rtc alarm set") at 38302 ms, 19.1 s later
- The chip matches second, minute, hour and day of month only, with no month field: a target more than about one month ahead fires early
- `hy_clock_alarm_take` logs `rtc alarm fired at <utc>` and names the source, hardware interrupt or software due-now flag (added after the 2026-10-29 board check, which could only infer the fire from the re-arm; not yet run on the board)

## Audio

- Codec path ES8311 verified: `hy_audio_init` returns ESP_OK, the chime renders to 16319 samples at 22050 Hz, played in about 850 ms including 100 ms of trailing silence (748 ms before the silence was added)
- Volume 60 judged "fine" by ear on 2026-10-29
- Not yet checked: the "Play chime" button in Sound settings, and the repeat chimes every 2 min up to 5 times (device muted in an office)
- Cabinet open cues are rendered at boot from note lists (sine, 5 ms ramps, 22050 Hz, 200 ms of silence before and 100 ms after): GO 1319 Hz 250 ms; TAKE 880 Hz 120 ms twice with a 120 ms gap; REDO 440 Hz 400 ms; DONE 659, 880, 1319 Hz 120 ms each with 40 ms gaps; FAIL 659 then 440 Hz 250 ms each with a 60 ms gap. Each plays as its own open, write and close of the codec; up to 4 requests wait, and the chime queues behind them and is dropped only while another chime plays or waits; the chime buffer also starts with the 200 ms lead silence. Every cue request logs `cue <name>`. Owner test 2026-11-05 with no lead silence and GO 120 ms, TAKE 80 ms twice with a 60 ms gap: GO was not heard and TAKE sounded as one tone, so the codec and amplifier start after each open drops about the first 120 to 140 ms of a write (the whole 120 ms GO was lost, the second TAKE note, starting at 140 ms, was heard; inferred by ear, not measured); the 200 ms lead silence covers it. Not yet heard on the board: that two cues in a row both play and that the rising and falling cues are told apart by ear

## Gestures

Thresholds that worked on the panel (hands-on session 2026-10-29, build 5867131):

- Hard edge zone: 40 px (top edge down, bottom edge up from y 440, left edge right). 16 px at the bottom over scrolling content. No widget can take a stroke that starts there, except sliders
- Swipe: dominant axis at least 60 px and at least 1.5 times the other axis
- Tap: at most 16 px of movement and under 500 ms; a long press is at most 16 px and 500 ms or more
- Double tap: 300 ms between release and the next press, 40 px between the two points
- A stroke that leaves and returns to the start is not a tap: `max_dev` (maximum deviation from the start) must also be 16 px or less, not only the end-point distance
- A stroke that starts in the hard edge zone is never consumed by a widget, except sliders, which take it with a forced consume

Not yet measured on the panel:

- Edge gesture zone: 80 px (`HY_EDGE_GESTURE_PX`), provisional. `hy_gesture_classify` gives EDGE_RIGHT, EDGE_DOWN and EDGE_UP for a swipe toward the inside that starts less than 80 px from the edge (the bottom edge from y 400). Widgets that consume their strokes (lists, keyboard keys, rollers, text fields) still take them from 40 px inward, so the wider band only reaches strokes no widget took. A stroke that stopped a glide is never an edge gesture
- Over a scrolling list the exception is a stroke that starts in the band and moves inward while the list is already at that end (top band moving down with the list at its top, bottom band moving up with the list at its bottom): the list does not consume it (`hy_edge_stroke_passes`, called from `ui_input_consume` at the scroll start), its elastic over-pull is switched off for the stroke (the `LV_OBJ_FLAG_SCROLL_ELASTIC` flag, restored at the release), and the classifier gives the edge kind. Owed on the board: that the list does not stretch on such a stroke and that a stroke at the other end of the list still scrolls it
- Device check without a finger: `gesture bandright|banddown|bandup consumed` simulates a band stroke that a widget consumes (it stays), without `consumed` the stroke navigates

### Edge gesture zone basis and measurement

Why 80 px: the logged corner touches (TL 33,28 and BL 24,460, see "Touch orientation") put the first reported point of a finger pressed against the edge 13 to 33 px in (the corner log is TL 33,28; TR 466,29; BL 24,460; BR 460,466, so the bottom and right edges report 13 to 19 px in; the 16 px bottom hard zone over lists sits inside that range). A fingertip pad is 10 to 14 mm wide and the panel has about 12.4 px per mm (480 px over 38.8 mm), so a finger that must start fully on the glass reports its centroid 5 to 7 mm in, 62 to 87 px. 80 px covers most of that range and stays clear of the middle of the screen. The measurement replaces it.

Measurement with `touch trace on` (debug build, console; `touch trace off` stops it; off at boot, not saved). Each stroke logs one line with the prefix `trace`: the first reported point, its time after the touch interrupt, the second reported point and its time after the first, and the end point. Procedure, done by the owner with the device in its corner or case:

1. `touch trace on`
2. 10 swipes per edge (left to right, top down, bottom up) that start off the glass, the finger sliding in from the border
3. 10 swipes per edge that start on the glass against the obstacle, the finger placed as close to the edge as the corner or case allows
4. Note the distance of the first point from the edge for each stroke (x for the left edge, y for the top edge, 479 minus y for the bottom edge) and which gesture the `stroke` line after it reports
5. Set `HY_EDGE_GESTURE_PX` to cover the large majority of the on-glass strokes, then replace "provisional" here and write the measured values in the style of the "Firmware update from GitHub" section

Not yet measured on the board.

## Motion sensor

QMI8658A at 0x6b, driver `components/hy_board/src/qmi8658.c`. Sources: QMI8658A datasheet Rev A (QST, 2022), section and table numbers below, and the SensorLib QMI8658 driver (`SensorQMI8658.hpp`, master, read 2026-11-03). Values marked as measured come from the board on firmware v0.4.1-24-g7ce90fb (debug build), 2026-11-04, device lying flat on an office desk, on USB; everything else is from the sources.

Modes:

- Accel only (rotation, shake, Cabinet open stream path while the screen is on): CTRL2 0x26, +-8 g, 125 Hz; scale 4096 LSB/g
- Capture (Taught movement, teach and test): CTRL2 0x26 (accel 112.1 Hz, synchronised to the gyro), CTRL3 0x66 (+-1024 dps, 112.1 Hz; scale 32 LSB/dps), CTRL5 0x77 (accel and gyro low-pass on, mode 3 = 13.37 % of ODR, about 15 Hz), CTRL7 0x03; polled at 50 Hz with one 12-byte burst 0x35..0x40. 6DOF current at 112.1 Hz: 752 to 753 uA typical (DS table 17)
- Wake on motion (Cabinet open live, screen off): CTRL2 0x2D, +-8 g, low-power accel ODR code 13 = 21 Hz (47.6 ms), the lowest low-power rate with a period of at most 50 ms. Low-power accel current 42 uA typical at 21 Hz, VDD 1.8 V (DS table 15; 55, 35 and 30 uA at 128, 11 and 3 Hz)

Wake-on-motion rule: the chip compares the absolute slope between successive samples, per axis, with the threshold, not the deviation from a reference (DS 12.2 table 39 "the threshold of absolute of slope", 12.1, 9.1 "Slope(n) = Acc(n) - Acc(n-1)"). That any one axis is enough is an inference: WoM has no axis or logic setting, and the Any-Motion default is OR. The host emulation is `hy_cab_wom_hit` with `hy_cab_wom_prev`, the sensor sample 48 ms back interpolated from the 50 Hz stream.

Register sequence to arm (DS 12.5 figure 25): CTRL7 0; CTRL2 0x2D; CAL1_L 0x0B = threshold in mg (1 to 255; 0 disables WoM); CAL1_H 0x0C = pin select (bit 6: 0 INT1, 1 INT2), initial level 0 (bit 7), blanking 4 samples (bits 5..0; 190 ms at 21 Hz, past the 3 / ODR settling); CTRL9 command 0x08 with the STATUSINT 0x2D bit 7 handshake (CTRL8 bit 7 = 1, so a command never pulses INT1); CTRL1 output enable for the chosen INT pin (bit 3 INT1, bit 4 INT2, push-pull); CTRL7 0x01. Exit (DS 12.6): CTRL7 0, CAL1_L 0, command 0x08, outputs high-Z. Every mode change goes through that exit. Interrupt behaviour per DS 12.4: the line toggles on each event and stays; reading STATUS1 0x2F (bit 2) clears the WoM bit and returns the line to its initial level. The firmware arms the light-sleep GPIO wake on the level opposite the one read at arming.

Interrupt pin: selectable at run time (`imu pin [1|2 [17|21]]` on the debug console). Default INT1 on GPIO 17, INT2 on GPIO 21 as the alternative. Measured: the chip's INT1 is wired to GPIO 17 (`imu wom 1`: GPIO 17 follows the chip's INT1 bit in STATUSINT, GPIO 21 stays low). The line toggles on each event and holds the new level: over 30 s at 1 mg, 655 level changes by 10 ms polling and 655 interrupt edges, one change every 40 to 50 ms (each 21 Hz sample over the threshold), STATUS1 0x04 at the end. Registers measured: powered down CTRL1 0x41, CTRL7 0x00, CTRL8 0x80; accel only CTRL1 0x40, CTRL2 0x26, CTRL7 0x01; armed CTRL1 0x48, CTRL2 0x2d, CTRL7 0x01.

Gyro: range +-1024 dps, values in deci-dps (raw x 10 / 32). Turn-on per datasheet: t1 typical 150 ms plus 3 / ODR (27 ms at 112.1 Hz), about 177 ms (DS table 8, 7.3). The firmware masks the gyro for the first 220 ms of every sequence (`HY_CAB_GYRO_START_MS`), teach and live alike, and holds the accel samples of the same span at the trigger sample, the last good reading taken before the switch to accel and gyro (on the wake-on-motion path one reading from the armed low-power stream, taken right after the interrupt and before the switch, which starts the capture and is its sample 0 as on the stream path; the rest vector stands in when that read fails; the debug log prints that read minus the rest vector as `trigger read ok, minus rest x y z mg`, or `failed, rest used`), so the capture segmenter and the features never see the start-up disturbance (`hy_cab_cap_feed_held`).

Gyro measured (`imu cap`, 11 runs, board still):

- After `hy_board_imu_capture_on` the data registers keep their last values (not zero) until the first new sample, 100 to 140 ms later. The `imu cap` line therefore reports the first new sample (the first read that differs from the registers read right after the switch) and the settle time (end of the last sample with an accel step of 200 mg or more or a gyro over 10 dps)
- The first new samples are disturbed on accel and gyro alike (accel up to 1.7 g, gyro up to 108 dps on a still board); the last disturbed sample was at 180 to 201 ms, settled from 220 ms on every run. `HY_CAB_GYRO_START_MS` is 220 (11 runs, rounded up to 20 ms), and the accel is held over the same time
- Re-measured on firmware v0.4.1-28-g8b697c9 (debug build), 2026-11-04, 10 runs of `imu cap 1`: first new sample at 119 to 141 ms, settled at 199 to 220 ms by the firmware's rule (6 runs at 220 ms, 4 at 199 to 200 ms). The 220 ms mask covers every run, with no margin on 6 of them
- Still noise over 5 s after settling: largest absolute value 1.2, 2.3 and 1.0 dps (x, y, z), mean offset 0.8, -2.0 and -0.5 dps
- The sign of z for a clockwise turn is not measured yet (needs the board turned by hand)

Any movement trigger counts on the motion recordings (`host_tests/data/motion`, accel only, `test_cab_rec.c`), slope per 48 ms sensor sample, 2 s holdoff:

| File | sens 1 (100 mg) | 2 (64) | 3 (40, default) | 4 (37) | 5 (34) | peak slope | still-part peak |
| --- | --- | --- | --- | --- | --- | --- | --- |
| carry_walk | 33 | 33 | 33 | 33 | 33 | 1984 | none |
| flat_spin | 12 | 12 | 13 | 13 | 13 | 431 | none |
| putdown_pickup | 8 | 8 | 8 | 8 | 8 | 1288 | 21 |
| rotate_cycle | 7 | 8 | 11 | 12 | 12 | 723 | none |
| shake_firm | 10 | 12 | 15 | 15 | 15 | 10901 | none |
| shake_light | 6 | 8 | 11 | 12 | 12 | 4167 | 17 |
| shake_live_arm | 0 | 0 | 0 | 0 | 1 | 35 | 26 |
| shake_live_combo | 6 | 7 | 7 | 7 | 7 | 15307 | 30 |
| table_knock | 0 | 1 | 1 | 1 | 2 | 90 | 7 |
| tap_desk | 6 | 7 | 9 | 10 | 11 | 908 | 31 |
| tap_double | 2 | 3 | 5 | 5 | 5 | 401 | 21 |
| tap_held | 7 | 9 | 13 | 13 | 13 | 880 | none |
| tilt_diagonal | 8 | 10 | 10 | 10 | 10 | 853 | none |

- The largest slope in a still part of any recording is 31 mg (tap_desk), under the most sensitive step, 34 mg
- A synthetic door swing peaks at 48 mg slope when it starts smoothly and at 126 mg when it starts with a jump. The default, 40 mg, catches the smooth swing down to 0.83 of its nominal speed. Catching that door and ignoring table_knock (peak 90) cannot both hold, so the default favours the door: at the default table_knock gives 1 trigger and flat_spin 13. The trigger only wakes the CPU; the device reacts only with a due dose and at most once every 2 minutes
- Wake-on-motion noise measured in low-power mode (`imu wom`, 30 s each, device still on a desk): 655 events at 1 mg, 534 at 4 mg, 225 at 8 mg, 10 at 16 mg, 0 at 40 mg. Live at 40 mg over about 20 minutes in an office with people at the desk: 7 interrupts. The 50 Hz stream on the same desk: largest slope between successive samples 8 mg over 60 s
- The slope of a real cabinet door is to be measured

Taught movement matcher margins at sensitivity 3 (`test_cab_rec.c`, `test_cabmatch.c`; these were made with 3 takes, the device now teaches 5, and the host tests build the 3-take models with `hy_cab_model_build_n`):

| Model | d_self | Threshold | Largest positive | Smallest negative |
| --- | --- | --- | --- | --- |
| putdown_pickup (recording, accel only) | 1.898 | 2.000 (clamped at the upper bound) | 1.053 (augmented variants) | 3.072 (carry_walk window at 60 s) |
| synthetic door open | 0.345 | 0.552 | 0.289 | 1.880 (door close) |
| synthetic tilt | 0.706 | 1.129 | 0.629 | 4.369 (door open) |
| synthetic lift | 0.232 | 0.372 | 0.200 | 2.545 (door open) |

- Threshold bounds 0.25 and 2.0; the upper bound sits a third below the nearest recording negative. The putdown_pickup model rests on 3 takes from one recording with rests padded in the replay; no held-out real positive exists yet
- Capture: from the trigger until 400 ms of stillness (accel steps within 40 mg around the current pose, gyro under 10 dps), 220 ms minimum, 4 s maximum. The recorded taps capture as 20 to 60 ms, so a tap cannot be taught
- rotate_cycle and tap_double give fewer than 3 captures and have no model

The template file holds 5 takes: at most 32 + 5 x (8 + 200 x 12) + 4 = 12076 bytes (`HY_CAB_FILE_MAX`); the model in memory is about 12 KB, held in PSRAM, never on a stack. A file with 3 or 4 takes still loads.

Measured on the board: motion task stack free minimum 3736 bytes of 6144 (debug build, after reactions, test mode and a teach); the release build was not measured. DIRAM used: 114977 bytes (debug), 113921 bytes (release). At boot the motion task arms wake on motion for about 100 ms before the screen comes on (`cabinet: armed any 40 mg`, then `motion: on`).

CTRL9 handshake wedge and recovery:

- Observed on the board (debug build, USB, no flag, 2026-11-05, once, not reproduced in three further cycles): after `scr off` and a wake, `motion: imu power up failed: ESP_ERR_TIMEOUT`, then `imu: ctrl9 0x08: ESP_ERR_TIMEOUT` every 1.1 s, then `cabinet: imu fault, feature paused`. `imu regs` read CTRL1 0x41, CTRL2 0x2D, CTRL7 0x00, CTRL8 0x80, CTRL9 0x00, STATUSINT 0x80: the chip was still in the wake-on-motion setting (CTRL2 0x2D), the acknowledge 0x00 was in CTRL9 and CmdDone (STATUSINT bit 7) was set and did not clear. A reset cleared it
- Path: the screen wake runs the motion task's power up, which first leaves wake on motion (`mode_exit`: CTRL7 0, threshold 0, the WoM command 0x08 through CTRL9). The CTRL9 handshake timed out (100 ms), the mode stayed "wake on motion" so every later call repeated the exit, and three I2C errors in a row paused Cabinet open (at that time until a settings change). The probable reason the wedge persisted: after a failed exit the driver powered the chip down with CTRL1 0x41 (bit 0 set, internal oscillator off) while the mode stayed "wake on motion", and every later exit sent 0x08 and the acknowledge to a chip with its oscillator off, which cannot run the command. The dump above reads exactly that (CTRL1 0x41, CmdDone set, acknowledge 0x00 in CTRL9). This is an inference from the datasheet, not confirmed on the board. The trigger of the first failure is unknown. The handshake is command, wait for STATUSINT bit 7, write 0x00, wait for bit 7 to clear (DS 5.10.1, 5.10.4); a lost or half done handshake leaves bit 7 set, which also passes for the answer of the next command if it is not acknowledged first
- Recovery in the driver (`ctrl9`): a CmdDone that is already set is acknowledged before a command; a timed out handshake is retried twice, each after an acknowledge (the retry count is in the log: `ctrl9 0x08: ESP_ERR_TIMEOUT, retry 1 of 2 after an acknowledge`, `recovered on retry N`); if it is still stuck the chip gets a soft reset (RESET 0xB0, RST_RESULT 0x80) and the powered-down configuration of the start-up, which drops the WoM setting (log: `soft reset and configure again`). The reset is checked before it is recorded: a sentinel (0x5A) written to CTRL3 is gone, RST_RESULT reads 0x80 and STATUSINT bit 7 is clear; if not, the recovery returns an error and the mode is not changed (CTRL3 is rewritten with 0x66, the value a capture start writes, so the sentinel never stays). A WoM exit counts as done after a confirmed reset; a WoM arm is repeated once on the reset chip. A failed exit that is not recovered (including a reset that is not confirmed) still leaves the mode "wake on motion" so the next power change repeats it, as before. A stuck handshake that is not recovered (retries failed and the reset not confirmed) is reported as ESP_ERR_INVALID_RESPONSE and pauses Cabinet open, apart from the settle timeout (ESP_ERR_TIMEOUT) of a moving device, which only retries the arm after 5 s. The WoM exit writes CTRL1 with the oscillator on before the CTRL9 command, so an exit that follows a failed one no longer talks to a chip with its oscillator off. The CTRL9 timeout stays 100 ms: a longer wait would lengthen the time the motion task is blocked. The worst case of a stuck command is about 1.1 s plus the reset, typically about 500 ms
- Recovery in Cabinet open: a paused feature is tried again at the next screen wake, at most four times an hour and at least 60 s apart (`hy_cabretry`), with the sensor start-up repeated if the sensor was lost. Each decision is logged (`cabinet: imu fault, retrying at the screen wake (attempt 1 of 4 this hour, ...)` or `no retry at this wake (next in N s ...)`). A settings change still retries at once
- Soft reset at boot, measured on the board (debug build 37338be, 2026-11-05): after RESET 0x60 <- 0xB0, 20 ms and five reads 10 ms apart, RST_RESULT 0x4D read 0x00 (expected 0x80), CTRL3 still held the sentinel 0x5A and STATUSINT was 0x00, so the soft reset was not taken, or not as documented. The register (0x60), value (0xB0), result register (0x4D) and result (0x80) match SensorLib `reset()`; the earlier boot logs show no reset warning, which only means RST_RESULT read 0x80 then (a value that can be left from the power-on reset), so the soft reset may never have taken effect on this board. At boot an unconfirmed reset is therefore a warning: the sensor is configured as before and CTRL3 is rewritten with 0x66, so the sentinel is not left behind. The chip configures and runs correctly without the reset. In the recovery after a stuck command an unconfirmed reset is an error and the WoM exit stays recorded as not done, so the next power call repeats it
- Owed (board): with the chip armed, write CTRL1 0x41 from the console, then run the exit and check that CmdDone clears (confirms the oscillator cause); read the CTRL3 value after a reset once and check that the confirmation passes in a real recovery
- Owed (board): the wedge cannot be provoked on purpose with a known recipe. To test the recovery, hold the I2C bus off the chip during a WoM exit (for example a long LVGL block from `shot` while the screen wakes from a sleep mode, as in the run where it appeared) and check the `ctrl9` retry and reset lines and that Cabinet open is live after the wake

## Splash

- Splash done in 1008 ms on both boots; maximum frame gap 74 ms inside the 900 ms animation (target about 50), measured on build 5867131 before the hidden views moved out of the splash

## Performance

Scheduler evaluation and Home refresh on the board (newlib, CLIB malloc):

- 3 active medicines: evaluation 34.3 to 35.6 ms (target 60 ms), `home_refresh` 8.8 to 9.2 ms (target 20 ms)
- 50 active medicines: evaluation about 141 ms (target 300 ms), `home_refresh` 91 to 94 ms (target 60 ms, missed). `hy_tile_view` costs about 1.8 ms per fixed medicine, 88 to 90 ms for 50 tiles; LVGL updates are 3 to 4 ms
- Picolibc was slower (3 medicines: evaluation 60 to 64 ms, `home_refresh` 33 ms; 50 medicines: 306 ms and 315 ms) because it re-parses the TZ string on every `localtime_r` and `mktime`; the project builds with newlib
- Internal heap free with 50 tiles: 44 to 49 KB (minimum 35 KB); with 3 medicines 97 to 151 KB
- TZ leak (found 2026-11-07, fixed): newlib's `setenv` never frees the string it replaces, and a longer value gets a fresh `malloc` from internal RAM. With a stored zone change record whose old and new zones differ in length (here `JST-9` and the 26-character Zurich rule), every evaluation switched the zone back and forth and lost about 40 bytes per switch: internal heap free fell about 3.3 KB every 5 minutes (about 39 KB/h) on USB with the screen on, and after about 4 h idle it was 32011 bytes free with a largest block of 24 bytes. The firmware now keeps TZ in one environment slot made once by `setenv` and writes later values into it in place (`hy_tz_put`); an unset TZ is written as `UTC0`. The leak predates the integrations; it was on v0.4.2 too

## Sockets

`CONFIG_LWIP_MAX_SOCKETS` is 14. The budget, also written in `components/hy_web/src/server.c` and `sdkconfig.defaults`:

- Web server: 7 (`max_open_sockets`; the least recently used one is purged when all are busy). The live-event WebSocket clients, at most 2, are part of these 7, as are the browser's page and API connections
- lwIP internal: 3
- Captive DNS: 1, in access point mode only
- MQTT client: 1
- Webhook HTTP client: 1 for one POST at a time, shared with the GitHub update check and download
- Spare: 1, used by the debug console `integ tcp` check

Total 14.

## Integrations

Measured on the board on firmware v0.4.2-43-g1ff8e51 (debug build), 2026-11-07, 3 active medicines, with the debug-console overrides only (RAM outbox, saved settings unchanged). The test PC sat on another subnet and did not accept connections from the device (`integ tcp` to both test ports: errno 116, connect timeout), so no event reached a receiver or a broker in this run. The figures below come from delivery attempts that fail.

- Flash: debug image 2561152 bytes, release image 2481216 bytes (budget 2831155). In the release image `hy_integ` takes 18587 bytes of flash, 1149 bytes of internal RAM and 178412 bytes of PSRAM; the MQTT client and its transport take 20142 bytes of flash (`espressif__mqtt` 14869, `tcp_transport` 4011, `mqtt_outbox_lib` 1070, `mqtt_utils_lib` 192)
- Idle with no destination on: internal heap free 93455 bytes (minimum since boot 84079, largest block 31744), PSRAM free 6744712 bytes; the outbox is not open
- Webhook override: the RAM outbox takes about 1.13 MB of PSRAM (PSRAM free 5612396 bytes); internal heap free 91487 bytes
- Capacity: `integ fill 1005` after 2 earlier events left 1000 waiting and 7 dropped when full, with none lost in the capture ring; `integ burst 128` lost none. The internal heap minimum stayed at 84079 bytes through both, so the RAM outbox and the capture ring sit in PSRAM
- Retry: after the first failed attempt (`timeout`) the next one was scheduled in 1 minute, after the second in 5 minutes
- MQTT client against a broker it cannot reach: internal heap free 88919 bytes before the connect, 80631 to 81267 bytes while the client retries, minimum 75663 bytes (about 8 KB for the client task and its sockets); events wait in the outbox (`pending mqtt` counts them) and the status shows `connect`
- Stacks: delivery task 8192 bytes, at least 5556 left unused over webhook attempts and the fill; MQTT task 6144 bytes, at least 4068 left unused over connect attempts (no session was established, so a connected session with discovery is not yet measured)
- `integ sign` gives the HMAC-SHA256 test value of RFC 4231 case 2
- After `integ off` and a reset: no override, outbox not open, internal heap free 93475 bytes
- The internal heap stayed above the 35840-byte floor in every measurement

Owed (board, with a receiver and a broker the device can reach): delivery and the signature seen by a receiver, the per-POST time over HTTP, rejected and paused webhooks, the order after a receiver outage, the drain time of 1000 events, MQTT state, events, commands, the clean stop and the last will, discovery and its cleanup scan, the internal minimum during a discovery burst and during a firmware update check with MQTT up, the TLS failure path, socket errors with a web UI tab open, and the live event that must not make the Dashboard refetch. File outbox: each append costs one 4 KB block erase, up to 4 KB of programming and a metadata commit on LittleFS; the time per append and any stall of the screen are not measured, because the overrides use the RAM outbox.

## Owed hardware checks

Verified by hand on firmware 2530f31 (2026-10-29): repeat chimes (5 plays at 2 min intervals, then silent), Play chime in Sound settings, detail scroll, due card dots, QWERTY note keyboard. Splash 1000 to 1009 ms with a 52 ms maximum frame gap over 3 boots. RTC alarm log line: hardware fire at the programmed second, software due-now fire within 1 s.

Still owed:
- Serial check A: waking stroke while a due card appears (`idle on`, `gesture hold`, `remindtest 0`, `gesture release left`: no snooze, nav stays `[due]`). The run on 2530f31 was inconclusive because real touches released the scripted hold
- Serial check B: idle Next after an early dose (take V early, `idle on`, the idle screen must not name the satisfied slot)

## Home grid

- Verified by hand on firmware 9c7539e: tile tap, Undo by finger, scroll with 5 medicines, and the panel's look against the mockup
- LVGL task stack minimum free: 6996 bytes

- Verified by hand on firmware 7e3466d: taps on other tiles while the logged toast shows do not log, Undo still removes the entry, and a second tap within 5 s after the too-soon warning logs the dose (serial log not captured for this check)

## Firmware update from GitHub

Measured on the board on firmware v0.4.0-16-ga1298af (debug build), 2026-11-02, on a Wi-Fi network without internet access, 3 active medicines, one live-event socket open.

- Check without internet: refused as `no_internet` after the 10 s connect timeout (10011 to 10032 ms over 10 runs); the live event shows `checking`, then `failed` with `no_internet`; `GET /api/update` follows the same states
- Check in access point mode: refused at once as `no_network`
- Internal heap for a check that ends at the connect timeout: free before 104975 to 105095 bytes, minimum during 85871 bytes (about 19 KB in use at the peak), free after within 1 KB of the value before on 7 of 10 runs and 1008 bytes lower on 3; free memory also moved by up to 3 KB with no run in progress, so no leak can be told apart at this resolution
- Update task stack: 5556 to 5596 bytes of 8192 left unused after a check (high-water mark about 2.6 KB)
- Certificate bundle (common set): 16742 bytes of flash in the release image
- Upload of the same image through `POST /api/ota`: 2408592 bytes written to the other slot in 25.6 s, worker stack 3392 bytes left, restart, confirmed 40 ms after the first scheduler pass; a text file answers 422 `not_hygeia` and an image cut at 600000 bytes answers 422 `corrupt`, both with the running slot unchanged

Measured on firmware v0.4.0-17-gc47d4da (debug build), 2026-11-04, on a Wi-Fi network with internet access (2.4 GHz, WPA2-PSK, RSSI -74 dBm), installing release v0.4.0 with the checksum check forced to fail so the device stays up:

- Check against GitHub: 2.6 to 2.8 s; internal heap minimum 81611 to 81623 bytes from about 106000 free before (about 24 KB in use at the peak); update task stack 3776 to 3780 bytes of 8192 left unused
- Release asset: two redirects, both to `release-assets.githubusercontent.com`
- Download of `hygeia.bin` (2227888 bytes) into the other slot: about 29 s; internal heap minimum 80447 bytes from 106291 free at idle (about 26 KB in use at the peak); update task stack 3552 bytes of 8192 left unused; a checksum mismatch is reported as `checksum` with the running slot unchanged
- `HY_UPD_MIN_INTERNAL` is set from this: 35 KB floor plus the 26 KB download cost plus 1 KB rounding, 63488 bytes
- A full install of v0.4.0 from the web UI on a phone restarted the device on v0.4.0 with medicines and settings unchanged, and a check afterwards reported up to date

## Battery investigation tools

Debug console only (the release build has none of this code). The tools split the battery draw into parts so each part can be measured on the board. No value is measured yet: every number below is owed to the owner runs, and no battery estimate is published until they exist.

The AXP2101 has no battery current register and no coulomb counter. Its ADC result registers (0x34 to 0x3D) hold battery voltage, TS, VBUS voltage, VSYS voltage and die temperature, and the fuel gauge (0xA4) moves in 1% steps. The battery voltage at 1 mV resolution, one reading a minute, is the proxy: a run is read as the slope of that voltage, not as a current.

Always on in the debug build, nothing to switch:
- `lsstat` (printed by `sleepstat` and by `pwrx`): light-sleep entries, the entries that ran, the entries that were rejected or woke at once (IDF reports the time spent in the reject path as a sleep, so a sleep under 1 ms counts here, apart from the sleeps that ran, and a wake pin that is already active shows up as many of these), the entries too short to try (an idle period under the minimum, no sleep attempted), the real time in light sleep, that time as a share of the screen-OFF-asleep time (residency; with `lsvbus` it can pass 100%, because the sleep on USB counts here and the per-state clock drops VBUS time), a histogram of the requested sleep length (under 50 ms, 50 to 200, 200 to 600, 600 to 1100, 1100 to 2100, 2100 ms and over; the bucket names the period of the waker), the hardware wake cause of each sleep that ran (timer, GPIO, other), the loops of the power, net and console tasks while a light-sleep mode is on, and the time on battery in each screen state (ON, DIM, OFF asleep, OFF held by the radio, OFF awake for another reason). The counters sit in RTC slow memory and follow the `sleepstat` rules: kept over a software, panic, watchdog or brownout reset, cleared by a power-on reset. They need `CONFIG_PM_LIGHT_SLEEP_CALLBACKS`, set in the debug build only; an existing local `sdkconfig` keeps the old value, and `lsstat` then warns and prints zeros
- Touch judgments (printed by `sleepstat`): the last 12 judgments of a touch that woke the CPU on a dark screen with Wake on single tap off, oldest first. Each line gives the outcome (W wake, S not a double tap, X ended by something else, such as PWR), the time from the wake to the first poll of the controller and what that poll saw (failed, no finger, finger), the number of polls, the down and up times of the first and second stroke in ms from the wake (-1 not seen), and the gate state at the end (0 idle, 1 first stroke down, 2 waiting for the second tap, 3 second stroke down). A first poll that sees no finger ends the judgment as noise, so a tap shorter than the wake latency is lost. The trace sits in RTC slow memory and survives a USB, software, panic, watchdog or brownout reset; a power-on reset clears it
- `pwrx mv`: the last 256 battery readings, one a minute (awake or asleep), in RTC memory, as CSV lines (`mv,<seconds since boot>,<millivolts>,<percent>,<screen state>` under the header `tag,t_s,mv,pct,scr`). The point carries no VBUS state: after a replug a charging point looks like a battery point until the voltage jumps. 256 points cover 4 h 16 min. `pwrx mv clear` empties the ring. The seconds restart at each boot
- `pmu rails`: read-only dump of the rail enable bits (0x80 DCDC1 to 5, 0x90 ALDO1 to 4, BLDO1 and 2, CPUSLDO, DLDO1, 0x91 DLDO2), the raw voltage codes (0x82 to 0x86, 0x92 to 0x9A) and the charge indicator 0x69. The bit order is from XPowersLib and is not yet checked against this board; the voltage codes are not converted

Flags (`pwrx <flag> on|off`, `pwrx off`, `pwrx`): kept in RAM, all off at every boot, named in the first line of every `sleepstat`. A flag acts from the next sleep or screen off, not retroactively.

| Flag | What it does | Wake-source risk |
|---|---|---|
| `touch` | At light-sleep entry (battery only, or with `lsvbus`) the touch controller is held in reset (GPIO 40 low, held through the sleep) and GPIO 11 is left out of the wake set; at the end of the sleep the controller gets its start sequence again (reset released, 50 ms, command mode write 0xD101), which makes each wake about 60 ms longer. The touch driver can release the reset line by itself after a failed read; the power task checks the line in the sleep loop, counts each release, pulls the line low again and logs a warning, and `sleepstat` and `pwrx` then print "pwrx touch: INVALID" until the flag is turned on again. A run with that line is not used. The setting Double tap to wake off uses the same path (same reset hold, same release guard, same start sequence at the end of the sleep) in release builds too; the guard then only counts and logs, since `sleepstat` is a debug command | No touch wake and no double tap while on. PWR key, user key, RTC alarm and the motion sensor still wake. A touch that fell inside the sleep is not seen |
| `gesture` | At light-sleep entry (battery only, or with `lsvbus`; not while `touch` is on) the touch controller is reset (GPIO 40 low 10 ms, 50 ms), gets the work-mode handshake (write 0xD11E, read 2 bytes at 0x0002, byte 1 should read 0x1E, up to 3 tries) and the gesture wake command 0xD104, and the log prints `touch gesture mode: handshake 0x.. (want 0x1e), mode write 0xD104 ..., int ..`. GPIO 11 stays in the wake set. Each INT pulse wakes the CPU, the power task reads the 10-byte report at 0xD000 itself (not through the driver, whose failed read resets the controller and so leaves the mode), logs it as `touch gesture: <10 bytes> code 0x.. x .. y ..: ...`, and takes byte 4 & 0xF0 == 0x10 as a tap. Two taps within 500 ms (HY_DOUBLE_TAP_MS plus 200 ms, counted report to report) and 40 px wake the screen; with Wake on single tap on, one tap does. At the end of the sleep mode the controller is reset and gets the driver's start sequence (about 70 ms). `sleepstat` prints the reports read, taps, other codes, failed reads and wakes since boot | Not checked on this board: whether the CST9220 enters the mode (the handshake byte says), whether its current drops, and whether the tap code and position layout match the CST9217 notes below. If the mode reports nothing, no touch wakes the screen while the flag is on; PWR, the user key, the RTC alarm and the motion sensor still wake |
| `nonet` | On battery the radio counts as idle at once and Keep Wi-Fi on battery is ignored, so the sleep mode is entered at the first screen off | None. The web UI is unreachable on battery. Turning the flag off does not restore the radio: it stays off on battery until USB or a Wi-Fi mode change |
| `panel` | After Sleep In the panel reset line (GPIO 39) is held low; at the next panel on the full board support package init runs (reset pulse, vendor table, brightness back to 0, held MADCTL resent) | None for wakes. Waking the screen takes about 1.4 s longer, and the vendor table switches the panel on at full brightness for part of that time, so the panel shows a full-brightness flash of undefined or old content for about 0.6 s (certain, not possible; the measurement is not affected) |
| `wakers` | The net task evaluates every 30 s instead of 1 s while the radio is off on battery, the console poll without a USB host waits 30 s instead of 2 s, and the power task loop in light sleep waits 5 s instead of 1 s | A PWR press, a VBUS change or a battery low or critical crossing is noticed up to 5 s late (the PMU interrupt is not a wake pin; the AXP2101 keeps the status bits until they are read). The radio can start up to 30 s late after a USB plug, a Wi-Fi start from Quick settings on battery waits for that tick, and the console answers up to 30 s late after a replug (type the command before replugging). The lwIP timers (ARP, ND6, DHCP coarse, 1 s each) are not changed |
| `lsvbus` | Light sleep is allowed with VBUS present, and the W_USB end of the sleep mode on a VBUS mismatch is skipped for that sleep mode | The USB Serial/JTAG pads are disabled in light sleep, so the PC console drops while the screen is off: use a wall charger, and wake with PWR. Turn Wi-Fi off first (`wifi mode off`): on USB the radio follows the saved mode and holds the sleep mode off, so the run would measure the awake current; the log warns when that happens. Charging current is part of the supply current unless the charger reports done |

`pwrx deepsleep <seconds> [delay_s]` (deep-sleep study, not a flag): after the wait the panel gets Display Off and Sleep In, the touch controller is held in reset (GPIO 40 low), the amplifier enable (GPIO 46) goes low, the QMI8658 is powered down, the pads of GPIO 39 (panel reset), 12 (panel CS), 40 and 46 are held, and the chip enters deep sleep with a timer wake and an ext1 any-low wake on GPIO 13 (RTC INT) and GPIO 18 (user key), both with the RTC pull-up. No AXP2101 rail is switched. The wake is a full boot with reset reason "deep sleep"; the debug build releases the pad holds at the start of every boot. PWR, USB, touch and motion do not wake it. Not run on the board yet: the current, whether the two wake pins hold their level through the sleep, and the boot after the wake are owed.

Left out: a `codec` flag (ES7210 power down and an ES8311 open and close cycle). The ES7210 is never initialised by the firmware and the driver call needs a device handle the firmware does not create; the change was neither cheap nor verifiable without the board.

Result of the setting Double tap to wake, which holds the controller in reset the same way as `touch` while the screen is off in light sleep: about 3.0 mA with it off against about 7.3 mA with it on (the two figures of the run below).

`pwrx gesture` did not save current on this board: screen OFF with `gesture` on 7.5 mA against 7.3 mA without it, and a double tap did not wake the screen (USB meter run 2026-11-05).

Double tap held in the hand (2026-11-06, battery, screen OFF): with the board held loosely a double tap once did not wake the screen, while on the desk or held firmly it did; a second run with a loose hold woke every time. Not explained yet; the touch judgment trace above is in the debug build to catch a repeat.

USB meter run 2026-11-05 (wall charger, battery full and charge done, `lsvbus` on, values after the charger's top-up of about 90 s settled): screen OFF in light sleep 7.3 mA; screen ON, no touches, 42.5 mA; screen OFF with `touch` (controller held in reset) 3.0 mA, so the touch controller costs about 4.3 mA while the screen is off; screen OFF with `panel` 7.5 mA, so cutting the panel power saves nothing measurable; screen OFF with Wi-Fi client connected 90 mA. The Wi-Fi figure is with VBUS present, where the radio runs without power save (`WIFI_PS_NONE`) and holds light sleep off; on battery it uses `WIFI_PS_MIN_MODEM`, not measured. The supply current includes the PMU and charger overhead on VBUS, so the battery-only figures are likely a little lower.

Touch controller low-power modes (sources read 2026-11-05; no datasheet or register map for the CST92xx family was found, and none of the sources names the CST9220 itself or gives a current figure):

- Hynitron's own CST92xx driver (file `hyn_chips/hyn_cst92xx.c`, copyright 2025 Hynitron, shipped in LilyGo's T-Display-S3-Long, https://github.com/Xinyuan-LilyGO/T-Display-S3-Long/blob/3deece89098f25e7d155e41e4e0f5dd8b368ab02/lib/hyn_driver_for_esp32/hyn_chips/hyn_cst92xx.c, and in the Rockchip Linux kernel under `drivers/input/touchscreen/hyn/`): a work mode is set by writing 0xD11E, reading 2 bytes at 0x0002 until byte 1 is 0x1E (3 tries), then writing the mode: 0xD109 normal, 0xD104 gesture, 0xD107 low-power scan, 0xD105 deep sleep. Its suspend uses deep sleep, its resume is a reset (RST low 8 ms, 50 ms) and 0xD109. A gesture report has `buf[4] & 0xF0` above 0; 0x80 is a palm, otherwise `buf[4] & 0x70` is the gesture
- SensorLib `TouchDrvCST92xx` (https://github.com/lewisxhe/SensorLib/blob/60868589ef1fddfc49560002131737b893e847b6/src/touch/TouchDrvCST92xx.cpp): `sleep()` writes the handshake, 0xD101, then 0xD105; the header says the chip cannot be woken from sleep without the reset pin. It defines 0xD106 (disable low-power scan) and 0xD10F (low-power mode) but never sends them. The Waveshare repository for this board ships an older copy of this library and lists the CST9220 in its README
- Bench notes on a CST9217 in the octowhere project (https://github.com/CordlessCoder/octowhere, `docs/hardware-notes.md`, third-party measurements): 0xD104 entered from normal mode pulses INT once per gesture, as a lift report with the gesture in byte 4 and the position (0x10 a tap; 0x30, 0x50, 0x60, 0x40 swipes); a double tap comes as two taps 127 to 188 ms apart; entered from the command mode 0xD101 the controller keeps reporting every contact and adds the code to the lift report; only a reset leaves the mode. Report rate, INT behaviour and lift detection are fixed in the firmware (no register); INT is low about 2.3 ms per report, every 10 ms while a finger is down; 0xD107 still reports a held finger every 10 ms
- The Waveshare touch component in this build (`waveshare/esp_lcd_touch_cst9217`) has no sleep or gesture function: it resets the controller, writes 0xD101 (the command mode, in which the controller reports every contact) and reads 0xD000

So deep sleep (0xD105) cannot report a touch, and the gesture wake mode (0xD104) is the only candidate that keeps a double tap; whether it draws less than the 4.3 mA of the scanning controller is not stated anywhere and is for the USB meter (`pwrx gesture`). The firmware resets the controller before 0xD104 so that the mode is entered from normal mode, not from the driver's command mode. The 4167 touch interrupts while asleep over about 9.8 h of sleep in the earlier run are consistent with the command mode reporting every contact (every 10 ms while a finger is down, per the octowhere notes); in the gesture wake mode the controller should pulse once per gesture instead, which `sleepstat` shows as touch irqs while asleep next to the gesture reports read.

Owed to the owner runs: the screen-off floor, the touch controller scan current (slope with and without `touch`), the share of time awake in normal use, the radio tail after unplugging, the per-flag effect of `panel` and `wakers`, and whether the rail dump shows a rail that feeds only the panel, the SD slot or the codecs. The USB meter path (a wall charger, a full battery and `lsvbus` on) gives a per-flag current in minutes if a meter with 0.1 mA resolution is available.
