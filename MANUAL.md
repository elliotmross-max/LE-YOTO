# LE-YOTO • Player manual • 0.3.0

## Start playing

Load the le-yoto module folder using your Schwung setup. Start with low monitor volume. Select LE-YOTO as a sound generator. The initial sound is Rung Bass. Turn the first six knobs to mix oscillator pairs, then use cutoff and volume. This build plays one note at a time.

Program 000 is Blank Slate, a silent initialization patch. Programs 001–800 follow the original global IDs. The first 20 introduce each category. The remaining 780 are in blocks of 39. The generated presets.csv pairs each new name with its source and category. Programs 801–805 are calibration patches.

## Morph a held note

1. Hold middle C. Open **XY Field**. Set Amount to 10 and Glide to 3.
2. Set Field Y to 0 and sweep Field X from 0 to 9. Try Y at 5 to blend both rows. At Y 10 you hear only the bottom row.
3. Turn Shuffle for a different set of eight unique sounds. The starting preset and Shuffle together determine the selection. Saving the module state retains that selection.
4. Open **Variations**. The eight encoders correspond to A through H. Raise one to 10 to travel to that slot. Turn it down as you raise the next. Equal pulls point toward their midpoint, which can pass through another sound.
5. Return all pulls and Amount to zero for the starting sound. Changing the base preset deals a new group and clears the pulls. Glide survives the change.

| Field Y / X | 0 | 3 | 6 | 9 |
|---|---|---|---|---|
| 0 | A | B | C | D |
| 10 | E | F | G | H |

The grid follows the [KORE 2 Sound Variations layout](https://www.fullcompass.com/common/files/12789-NativeInstrumentsKore2UsersManual.pdf#page=85). LE-YOTO uses bilinear interpolation between up to four neighboring slots. It blends synth parameters and pin strengths in a single voice. With no pulls, Amount sets the balance between the base and field. Pulls also raise the field contribution. Glide smooths changes in short processing blocks with a time constant from 12 to 812 ms. Extreme tuning differences can create audible pitch sweeps. The web grid illustrates the controls offline. On Move these are encoder pages.

## Motion

Morph at 0 is low-pass, 5 is band-pass and 10 is high-pass. Try Morph 3, LFO Rate 5 and LFO Depth 2 with a resonant patch. Rate spans 0.03–15.36 Hz. Depth sweeps up to 4.5 octaves either way. Only signals routed through H reach this filter.

Drift detunes the three oscillators slowly. Sub adds a sine one octave below the key and Fifth adds a sine a perfect fifth above. Fold reflects waveform peaks for extra harmonics. Width offsets a delayed signal in opposite directions across the stereo pair. These effects are neutral on preset load.

## Matrix and envelope

Select Row 1–16 and Column 1–16 (A–P), then Pin. Use 0 to clear, 1 for red, 2 for green and 3 for white. Their gains are 0, 1, 0.69 and 0.19. Both source red tolerances map to red. Stick X and Y are centered at 5 and are separate from the variation field.

Rows 1–7 carry output returns, oscillator 1, oscillator 2, oscillator 3 square, oscillator 3 triangle and noise. Rows 8–14 carry pitch, velocity, filter, contour, shaped signal, ring product and reverb. Rows 15 and 16 assign joystick controls.

A/C feed outputs. D feeds the envelope. E and F multiply. G feeds the spring model. H feeds the filter. I/J/K control pitch. L/M/N control decay, spring mix and cutoff. O/P affect output levels. Direct outputs can drone. Use low levels when patching feedback.

On Sine reference (801), clear D3 and set H3 red. D10 already feeds the filtered return to the envelope. Lower cutoff and try the Motion page. Repeat at 10 waits for another key. Lower values cycle while held.

## Current limits

Audio is approximate. Polyphonic programs play in mono. Studio effects, arpeggiator, alternate wiring charts, metering and complete output processing are absent. The importer retains original settings locally in factory.json. The sound engine uses a subset. The filter, gain staging, envelopes and spring are independent models. Some patches drive the output limiter. Tests cover native renders and state, with device performance and host recall still unverified.
