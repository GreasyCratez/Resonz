# Resonz

A **resonator bank** for Akai MPC standalones, by GreasyCratez. Up to 32 narrow, ringing filters stand between two
frequencies; whatever you feed them sets them ringing. Drums turn into chimes, noise into chords.

![Resonz](docs/screenshots/resonz.png)

One of the eight tools of the **Lab set** ([Bandz](https://github.com/GreasyCratez/Bandz), [Combz](https://github.com/GreasyCratez/Combz), [Swarmz](https://github.com/GreasyCratez/Swarmz), [Orbitz](https://github.com/GreasyCratez/Orbitz), [Frostz](https://github.com/GreasyCratez/Frostz), [Spiralz](https://github.com/GreasyCratez/Spiralz), Resonz, [Shufflez](https://github.com/GreasyCratez/Shufflez)):
our own takes on classic studio sound-design tools, asked for by a member of our Discord. The idea is classic; the
code, numbers and drawings are our own (see [docs/DESIGN.md](docs/DESIGN.md)).

## Controls

Everything is on **one page**: sixteen controls in four Q-Link columns, and an XY pad.

| Column | Controls |
|---|---|
| **1. The bank** | Center, Span, Filters, Resonance |
| **2. Spacing and movement** | Curve, Random, Retune, Slide |
| **3. Output of the bank** | Stereo, Tilt, Drive, Scale |
| **4. The same on every Lab tool** | Wander, Glide, Mix, Level |

- **The XY pad** moves Center (left / right) and Span (up / down). The two knobs and the pad always agree.
- **Center** is the middle of the bank (59 Hz to 15 kHz). **Span** is its width (0.1 to 8 octaves). Resonators that
  would fall below 40 Hz or above the top of the hearing range are held at the edge.
- **Filters** is the number of resonators, 2 to 32. (The limit keeps the load sensible on 32-bit MPCs.)
- **Resonance** is how long they ring, from about 5 ms to 10 s. At the shortest settings very low resonators ring a
  little longer than that.
- **Curve** spaces them: 0 = evenly by pitch, +100 = evenly in Hz, below 0 = crowded at the low end.
- **Random** moves each resonator off its place, at 100 % anywhere from an octave down to a fifth up.
- **Retune** (off to 20 per second) is how often one resonator, picked at random, gets a new random place. It is heard
  only with Random above 0. **Slide** is how long a resonator takes to get to its new frequency.
- **Stereo** pans the resonators apart (bass stays near the middle). The bank hears the input in mono; Mix keeps your
  stereo dry signal.
- **Tilt** favours the low or the high resonators. **Drive** is the level into the bank.
- **Scale** snaps every resonator to a note: Free, Chromatic, Major, Minor, Penta (major pentatonic) or Fifths, all
  on A (A = 440 Hz).
- **Level matching:** ringing filters can pile a held note up far above what went in, so the wet signal is turned down
  (never up) when it gets louder than the input. Because of this Drive mostly changes the sound, not the volume, once
  the wet has reached the input's level.
- **Glide** (0 to 30 s): pick another preset and the continuous controls morph to the new preset in its Glide time
  (Filters and Scale change at once). A knob you turn by hand is never slowed down.
- **Wander** lets the pad's two controls drift slowly at random.
- **Mix** at 0 % gives back the input untouched. **Level** is the plugin's output.

## Programs

12: Resonator Bank, Glass Chimes, Minor Choir, Fifth Drone, Metal Plate, Low Body, Wooden Bars, Restless Bells,
Sliding Swarm, Narrow Howl, Chromatic Rain, Slow Weather.

**MPC Sample (Knob FX)**: Center / Span / Mix, SHIFT: Resonance / Filters / Random.

## Install

Copy the folder `GreasyCratez - VST - Resonz` into a `VST2 Plugins` folder on a drive of the MPC. Needs **MPC OS
3.10.1 or later** with **Preferences -> Enhancements (Beta) -> Enable Enhancements and External Plugin Support** on. It
is an effect, so it also runs on the **MPC Sample** as Knob FX (firmware 1.4.0 or later; MIDI Config -> Dev
Enhancements (Beta) -> Custom Plug-In Support), installed through the microSD card in SD Card Access mode.

## Status

0.2.1, the first public release, is **tested on an MPC Key 61** (MPC OS 3.11). Also passed on the PC: DSP tests (resonance
frequencies and ring times measured, scale snapping, curve, retune, full resonance bounded, every program rendered),
stress test, host simulator, 32-bit and 64-bit MPC builds validated, `logo_check`, `preset_report_check`,
`level_check`, `wet_check` (no FAIL; small WARNs on the bright programs Glass Chimes and Chromatic Rain),
`knobfx_check`, `preview_ui`.

Levels: with sustained notes the dark or narrow programs sit a few dB under the input (Narrow Howl on a pad about
-5.5 dB). With a drum break the wet is some dB under the input, and programs tuned far above the drums (Glass Chimes)
are clearly quieter.

CPU: about 0.8 % of one PC core with 32 moving resonators; the cost on an MPC has not been measured.

Not implemented: more than 32 resonators, a separate stereo bank per channel, other scale
roots than A, tempo sync, a BENT page.

Build: `python tools/build_all.py`. Tests: `python tools/run_tests.py`.

## Changes

- **0.2.1** (2026-12-22): first public release. Pale panel with black knobs, one colour per column and its own badge.
  The sound, the controls and their order are those of the unreleased 0.1.0.

## Contact

Found a bug? Open an issue here with the plugin version, your MPC model and MPC OS version.
Anything else: [support@greasy.wtf](mailto:support@greasy.wtf). New releases and announcements:
[Discord](https://greasy.wtf/discord). Made something with it? We love being tagged:
[X @GreasyCratez](https://x.com/GreasyCratez) · [Instagram @greasy.wtf](https://instagram.com/greasy.wtf) ·
[Reddit u/GreasyCratez](https://www.reddit.com/user/GreasyCratez/),
or post it in #show-and-tell on [Discord](https://greasy.wtf/discord).
All GreasyCratez plugins: [greasy.wtf/cratez](https://greasy.wtf/cratez) and [mpcplug.com](https://mpcplug.com).
The plugins are free. [Leave a tip](https://ko-fi.com/greazy).

## Licence

MIT, (c) 2026 GreasyCratez. Fonts in `tools/fonts/` are under their own free licences, files beside them.
