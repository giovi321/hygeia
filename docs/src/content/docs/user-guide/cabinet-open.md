---
title: Cabinet open
description: Remind when the cabinet is opened and a dose is due, with any movement or a movement taught on the device.
---

Cabinet open reminds you of a dose when you open the cabinet where the medicines are kept. Mount the device on the inside of the cabinet door. When the door moves and a dose is overdue or due soon, the device chimes, lights the screen, or both. When no dose is due, nothing happens.

Cabinet open is off by default. Turn it on in Settings › Cabinet open on the device, or on the Cabinet open page of the [web UI](../web-ui/#cabinet-open). Every option is on both.

## Triggers

Trigger has two choices:

- Any movement: the motion sensor reacts to any movement stronger than the set sensitivity. Nothing to teach. This is the default
- Taught movement: you teach the device one movement, and only a movement close to it counts. The movement can be anything, not only opening a door. Taught movement can be chosen only after a movement is taught; until then the device shows "Teach the movement first". Saving a taught movement switches the trigger from Any movement to Taught movement, and forgetting it switches the trigger back

Sensitivity goes from 1 to 5 and shows as "3 of 5" (the default). With Any movement it sets how small a movement wakes the device. With Taught movement it sets how close a movement must be to the taught one: 1 is the strictest, 5 the loosest.

The default sensitivity, 3 of 5, is set to catch the door opening, even a slow one. A knock on the door or a bump on the cabinet can therefore wake the device as well. That costs a little battery and nothing else: without a due dose the device stays dark and silent. If knocks bother you, set a lower sensitivity or use Taught movement.

## Mounting

- Fix the device on the inside of the cabinet door, so it moves with the door. A device that can slide or lift on its own counts those movements too
- The screen can face into the cabinet. Teaching, checking and testing use tones, so you do not need to see the screen while you do the movement
- The device can be mounted in any of the four orientations; teach the movement in the orientation you use
- After you move the device to another place on the door, or to another door, teach the movement again

## Teaching the movement

Teach the movement on the device: Settings › Cabinet open › Teach the movement. The page says "Do the movement 5 times. After Start, put everything back and wait. High tone: do the movement. Two low tones: got it, go back and wait." Tap Start. Start and the page text then give way to a counter ("1 of 5"), five dots and a status line, and Cancel is the only button.

After Start the device shows "Get ready" for 5 seconds. Use them to put the device, and whatever it is fixed to, back where it was: the tap on Start moved it. Movement in these 5 seconds is ignored. For each of the 5 takes:

1. "Hold still": keep the device still for about a second. The device waits up to 20 seconds for that
2. "Now" and a high tone: do the movement
3. Stop and hold still. "Got it" and two low tones end the take (takes 1 to 4). Then go back to where you started and wait. The device ignores movement for 5 seconds, then shows "Hold still" for the next take

The device always signals with sound as well as the screen, so you do not need to see the screen while you do the movement:

| Sound | Meaning |
| --- | --- |
| One high tone | Now: do the movement |
| Two low tones | Got it: go back to where you started and wait |
| One long low tone | Too small, too long or looked different: wait for the next high tone and do it again |
| Three rising tones | Saved. The test recognised the movement. In the counting test (see Test mode) also: a movement was seen |
| Two falling tones | Teaching stopped. The test did not recognise the movement, saw none, did not get a still device, or stopped |

The tones play at the set volume, also when the sound is off or do not disturb is on. Two sounds in a row both play.

The fifth take, and a take asked for again after "That one looked different, do it again", play no "got it" tones, because the device builds the template right after them: within a moment the device plays the long low tone (one take looked different), the falling tones (teaching stopped) or the rising tones (saved). After the fifth take the device compares the five. If one of them looks different from the others, it shows "That one looked different, do it again" and asks for that take again (at most twice; after that the takes are kept as they are). When the five agree, the page changes to "Movement saved" with "Test it now?" and the buttons Test and Done. Done closes the page. Taught movement is then the trigger: if the trigger was Any movement, the device sets it to Taught movement when the movement is saved.

A movement must:

- Last at least about a quarter of a second. A tap or a knock is shorter and cannot be taught. The device shows "Too small, do it again" and plays the long low tone
- Last less than 4 seconds. A longer one shows "Too long, keep it under 4 seconds"
- Have no pause in it. A pause of 400 ms or more ends the take, so a movement with a stop in the middle is cut at the stop

If the device sees no movement for a minute after "Now", it shows "No movement, teaching stopped" and plays the falling tones. If the device does not stay still for a second within 20 seconds, or the takes give nothing usable, it shows "Teaching stopped": tap Start to begin again. Leaving the page also stops teaching, and the movement taught before stays as it was. If the device cannot start teaching (for example after a sensor fault), Start and Teach again show the message "Teaching cannot start now" and the page stays as it was. The screen stays on while teaching runs (it neither dims nor turns off, also on battery); the normal screen timers resume when teaching ends or you leave the page.

The taught movement is kept across a restart. Settings › Cabinet open › Forget the movement removes it after the question "Forget the taught movement?". The web UI has the same button. When the trigger was Taught movement, forgetting also sets it back to Any movement. Without a taught movement, Taught movement does nothing.

## Checking the movement

Test on the "Movement saved" page checks the movement you just taught. The page then says "Put everything back and wait. After the high tone, do the movement once." and shows "Get ready", "Hold still" and "Now" with the same tones as in teaching. Do the movement once. The result:

- "Movement recognised" with the rising tones: the movement matches. Done closes the page
- "Not recognised. Teach the movement again?" with the falling tones: the movement was seen and does not match
- "No movement seen. Teach the movement again?" with the falling tones: nothing moved for a minute after "Now"
- "Not still, test stopped" with the falling tones: the device was not still for a second within 20 seconds. The page returns to "Movement saved" and Test starts it again. When the check was started from Settings › Cabinet open › Test, the page is headed "Test the movement" instead, with Done only, because nothing was saved just now
- "Test stopped" with the falling tones: the check was stopped from outside, by a sensor fault or the screen turning off. The page returns to "Movement saved" (or "Test the movement" after a check from the Test row)

The check uses the same trigger as the device uses in daily use. A movement too small to start a capture there does not start the check either, and ends as "No movement seen". So "Movement recognised" means the device would act on that movement.

After a miss, Teach again starts teaching at once, with the 5 seconds to get ready, and Keep closes the page and leaves the taught movement as it was. A movement that is too small or too long, or one the device could not capture, counts as a redo of the check: the long low tone, then wait for the next high tone. If the check cannot start after teaching, the page says "The test cannot start now". From the Test row a refused check shows that message as a toast and the page does not open. Cancel, or leaving the page, stops the check. The screen stays on while the check runs. The web UI shows "The movement is being tested on the device" and disables Start while it runs.

## Test mode

Settings › Cabinet open › Test, or Start under Test in the web UI, checks the trigger without reminding.

When Trigger is Taught movement, Test on the device runs the same guided test of the taught movement as after teaching: see Checking the movement above, with the same tones, status lines, result screens and buttons. You can run it with the cabinet closed and listen for the tones.

When Trigger is Any movement, also while a movement is still taught, Test on the device runs the counting test of any movement at the set sensitivity. It shows "Do the movement." and counts "Movements" (a test started from the web UI does not open this page on the device). Each movement seen plays the rising tones. In the rare case of a Taught movement trigger on this page, a match plays the rising tones and another movement plays the falling tones.

The web UI test counts and shows distances as before, and plays no tones. It does not remind during the test. The screen stays on while the test runs, also when it was started from the web UI (it neither dims nor turns off, also on battery). The test ends when you leave the Test page on the device, when you press Stop in the web UI, when the screen is turned off (for example with the PWR key), when the taught movement is forgotten or after 10 minutes, and the normal screen timers then resume. Leaving the web page does not stop a test. When a test ends while the device shows the Test page, the page shows "Test ended. Open Test again to run it." and the counters stop. The web UI shows the counters live, and for each Taught capture its distance from the taught movement and the limit.

A good taught movement gives a match for nearly every opening and few matches for other things, such as closing the door, knocking or tapping the screen. If other movements match too often, lower the sensitivity or teach again.

## When the device reminds you

The device reacts when the trigger fires and a dose is:

- Overdue or open, including a dose you snoozed
- Due within the time set in "Remind if due within"

"Remind if due within" goes from 0 to 120 minutes in steps of 5 minutes. The default is 15 minutes. 0 shows as "Overdue only": the device reacts only to a dose whose time has come. For each medicine the time is cut to the medicine's own early window, so the device never reminds you of a dose that cannot be logged yet.

The reaction has two switches, both on by default:

- Chime: one chime, as for a due dose. The Sound switch, do not disturb and quiet hours silence it. With Light the screen off, the reason shows at the next wake of the screen
- Light the screen: the screen turns on as for a touch. Do not disturb and quiet hours do not block it. When the screen is already on, nothing happens

When the screen lights and a dose is open, the due card shows. When the dose is not due yet, the device shows Home with the note "Next: Vitamin D at 08:00" for 5 seconds, naming the medicine and its time. The due card itself appears at the dose time.

Nothing happens while you are using the screen: it is on and was touched, or a key was pressed, within the dim time (30 s by default). There is no chime, and the 2-minute pause below does not start. A screen that is on with nobody at it reacts as described here, as a dimmed or dark one does. On USB a due card keeps the screen on until the dose is logged, so the screen is often lit inside the closed cabinet.

With Light the screen off, the chime comes with a dark or dimmed screen. If the chime is silenced (Sound off, do not disturb or quiet hours) or the speaker does not work (the screen flashes instead), nothing is remembered. When it sounds, the device keeps the reason and shows it the next time the screen wakes, by a double tap, the power button or USB: when a dose is open the due card shows, and otherwise Home shows the "Next" note for 5 seconds. The note is dropped once it has been shown, when the dose is logged or becomes open, or when the dose time has passed.

The device reacts at most once every 2 minutes, however often the door opens. It does not react while the Undo toast shows, so closing the cabinet right after you log a dose changes nothing, and a shake still undoes it. Tapping outside the toast closes it early, and the device reacts again from then on.

When both switches are off, Cabinet open does nothing and the motion sensor is not used.

## Battery

While Cabinet open is on and a switch is on (and, with Taught movement, a movement is taught), the motion sensor stays powered in a low-power mode while the screen is off, and a movement wakes the CPU for a moment. The screen stays off unless the device reacts. Otherwise the motion sensor is powered down while the screen is off, as described in [Idle clock and power](../idle-power/#motion-sensor).

If the motion sensor stops answering, the device first tries to bring it back itself (a few retries, then a reset of the sensor). If that does not work, Cabinet open pauses itself, and tries again at the next time the screen wakes, at least a minute after the last try and at most four times an hour. A change of its switches, trigger or sensitivity, or switching it off and on, tries again at once. The Cabinet open page on the device shows "Paused: sensor fault" and the web page shows "Paused: the motion sensor did not answer. It is tried again when the screen wakes, or change a setting."

## Downloading samples

The Cabinet open page of the web UI has Download samples. It downloads `cabinet-samples.csv` with:

- The 5 takes of the taught movement (3 for a movement taught by an earlier version)
- The last 8 movements captured with Taught movement, from the test and from use. These are kept in memory only and are gone after a restart

Each row holds the time in milliseconds and the readings of the motion sensor at 50 per second: acceleration in mg and rotation rate in tenths of a degree per second. A `rest_` row before each movement gives the position the device was resting in.

The first columns are `kind,take,t_ms,ax,ay,az,gx,gy,gz`. Six more columns follow: `at`, `match`, `dist`, `thr`, `result` and `reaction`. They are filled on every row of a test or live capture, including its `rest_` row, and are empty for the taught takes. `at` is the time of the capture in UTC as Unix seconds, empty when the device clock was not set. `match` is 1 when the capture matched the taught movement and 0 when it did not. `dist` is the distance to the taught movement and `thr` the threshold it was compared with at that time, so a capture matches when `dist` is at or below `thr`. `result` is `done` when the capture was compared, `too_short` when the movement ended before it was long enough, and `too_long` when it ran on past the longest allowed. A too short or too long capture is never a match and has an empty `dist`. `dist` is also empty when there was no taught movement. `reaction` is what the device did with a live capture that matched, using the outcome names in [Last recognised opening](#last-recognised-opening). It is empty for a capture that did not match, for a test capture and while the outcome is not known yet. To trace a missed reaction, find the capture by its `at`, read its `dist` against `thr` and then its `reaction`. The file holds no medicine or log data. It is useful to check or tune the matching on a computer.

With Any movement there is no capture, so the file has no row for an opening; the outcome shows on the Cabinet open page only.

## Last recognised opening

The Cabinet open page of the web UI shows one line under the counters: "Last recognised opening: 08:03, chimed". It names the time in the device's time zone and what the device did the last time it recognised an opening (a match with Taught movement, any movement with Any movement). The line is "No recognised opening since start" until the first one, and the device forgets it at a restart. The page updates it when it loads or reloads.

| Line | Outcome | Meaning |
|---|---|---|
| chimed | `chimed` | The chime played; Light the screen is off |
| screen lit | `lit` | The screen was woken. Chime is off, or it was silenced or failed (not shown separately while the light is on) |
| chimed and screen lit | `chimed_lit` | The chime played and the screen was woken |
| no reminder: clock not set | `clock_invalid` | The device clock was not set, so no dose can be due |
| no reminder: no dose due | `not_due` | No dose was overdue or due within the window |
| no reminder: chime and light are both off | `no_switch` | Both switches are off |
| no reminder: within the 2-minute pause | `cooldown` | A reaction came less than 2 minutes before |
| no reminder: screen in use | `screen_in_use` | The screen was on and in use |
| silent: sound off | `silent_sound_off` | Chime only, and Sound is off |
| silent: do not disturb | `silent_dnd` | Chime only, and Do not disturb is on |
| silent: quiet hours | `silent_quiet` | Chime only, and it was inside the quiet hours |
| speaker failed | `speaker_failed` | Chime only, and the speaker did not work (the screen flashes) |

With Light the screen on, the screen was woken, so the result is `lit` or `chimed_lit` and a silent or failed chime is not named. Turn Light the screen off to see those reasons.
