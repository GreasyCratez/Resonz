# Resonz: design notes

## Where the idea comes from

A Discord member asked (2026-12-21) for a set of classic studio sound-design tools. Resonz is one of the eight: a bank of second-order resonators laid out between two frequencies.
Only facts and control ranges of the classic idea were used; no code, presets, text or artwork were taken.

## Ours

- A band of resonators between two frequencies (59 Hz to 15 kHz), a distribution curve, a random factor (at most an
  octave down to a fifth up), retuning, and an XY pad.
- At most **32** resonators (CPU on a 32-bit MPC). The longest ring is 10 s. Retune is one Poisson clock for the whole
  bank (20 Hz = twenty retunes a second on average).
- Added: **Slide**, **Tilt**, **Drive**, **Scale**, and the level governor.

Numbers that are our own choice:

- Ring time (to -60 dB) = 5 ms x 2000 ^ Resonance, the same at every frequency (70 % is about 1 s).
- Filter: a topology-preserving state variable band-pass in place of the direct-form recursion, because its frequency
  can move while it rings without the level jumping. Pole radius from the ring time; `k` is capped at 2 (Q one half).
  Peak gain one; both states pass `softLimit`.
- Frequencies 40 Hz to 0.45 fs. Curve below 0 uses position `u ^ (1 - 2 Curve)`, up to the third power.
- Frequency smoothing: one pole with a third of the Slide time, never under 5 ms. Ring time smoothing 20 ms, gains
  10 ms; a resonator that is switched off fades out.
- Sum normalised by `1 / sqrt(sum of squared Tilt gains)`; Tilt 100 % is 24 dB from the lowest to the highest.
- A colour gain `sqrt(f / 500 Hz)`, held to 0.6 .. 3, gives the high resonators back what music lacks up there.
- Make-up gain `7.0 x b^-0.4`, with `b = (1 - r^2) / 2` referred to 48 kHz.
- Pan: left, right, right, left, ...; the distance from the middle is scattered, and small for the bass.
- **Level governor** (house rule: the wet is never clearly louder than the input): input power tracked (100 ms up,
  400 ms down) and held with a 4 s decay, wet power tracked (35 ms up, 400 ms down); while the wet exceeds 0.68 of the
  held input power it is turned down (16 ms), and released over 300 ms. It only turns down. The ring-time tests switch
  it off (`setGovernor`), since it would otherwise reshape a lone impulse's decay.
- Output ceiling: `softLimit` scaled by 0.68, so straight up to 0.48 and never above 0.85.

## The Lab shell (shared by the eight tools)

`src/lab_shell.h`: Level, the tool's twelve controls, Mix, Glide, Wander. Glide morphs between presets: three or more controls changing in one block is taken as a preset pick and morphs over the new preset's
Glide time; a single knob never glides. Wander is slow random variation of the pad's two controls only.
The wet signal passes a soft ceiling just under full scale; a non-finite or runaway block resets the engine.

## Threads

None of our own. `prepare()` / `reset()` raise flags; `process()` does the work. The only host call from the audio
thread is the short report after a preset pick (`gc_preset_report.h`).

## The panel (0.2.0)

The owner asked for Strataz's white panel and its knobs, with colour coding (2026-12-22). `tools/lab_geom.py` places
everything, `lab_paint.py` prints the panel, `lab_plates.py` renders it in Blender (`tools/chassis/`), `lab_skin.py` adds
what moves. Columns A, B and C each have a colour: title tab, read-outs and lit key; column D is neutral on every tool.
A switch is a key cap that lights in its column's colour, with a lamp beside the word. The pad's picture is a drawing of
what the two pad controls do, not a meter; only the puck moves. The pad is 332 x 508 pixels (640 x 500 in 0.1.0).
