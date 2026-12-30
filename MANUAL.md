# LE-YOTO • Player manual • 0.4.0

## Start playing

Load the le-yoto module folder using your Schwung setup. Start with low monitor volume. Select LE-YOTO as a sound generator. The initial sound is Rung Bass. Turn the first six knobs to mix oscillator pairs, then use cutoff and volume. Open Voicing to change the default MONO mode.

Program 000 is Blank Slate, a silent initialization patch. Programs 001–800 follow the original global IDs. The first 20 introduce each category. The remaining 780 are in blocks of 39. The generated presets.csv pairs each new name with its source and category. Programs 801–805 are calibration patches.

## Voicing

| Mode | Notes | Playing behavior |
|---|---|---|
| MONO | 1 | Last note wins. Releasing it returns to a key still held. |
| DUO | 2 | Two independent envelopes and filters. |
| PARA | 8 | Up to eight pitches feed one filter and contour. The first key opens the envelope and the last release closes it. |
| POLY | 8 | Independent pitch, envelope, filter and matrix processing for each voice. |

DUO and POLY reclaim released voices first, then the oldest held voice. Changing mode clears notes and effects tails. The mode stays selected as you browse presets. Saving a patch stores the mode, waveform choices and effects settings. Older patch states load with the new features at their defaults.

**Wave 1–3** each offer Blend plus 65 shapes. Blend uses the oscillator's original two level controls and Shape. Selecting a new wave uses the sum of the two levels as amplitude. Start with one level raised. Try Organ, Bell, a narrow Pulse, Steps, Fold, FM, Sync or Phase. High notes use tables with fewer upper harmonics to reduce aliasing. Set the wave choices after selecting a preset.

## Schwung browser

Keep web_ui.html beside dsp.so and module.json. Open the Schwung manager Remote UI, select the slot hosting LE-YOTO and open its synth panel. Wait for “Schwung linked.” Choose a program by ID or use the arrows. Dragging the field clears the eight pulls and sets Amount to 10. Use Matrix to cycle pin strengths. Panic stops all voices and clears the returns. If the browser only shows the preview, open it through the manager.

## Tube, tank and tape

Drive raises the gain of an asymmetric saturation stage. Bias at 5 centers it. Turn Bias either way for more even harmonics. A little Drive goes a long way with eight voices.

Tank sends the tube output through a stereo spring model. Damp shortens and darkens its dense reflections. This return is separate from the per-voice spring in matrix row 14. Tape sends to three unevenly spaced heads. Time moves all three heads, Feedback controls repeat length and Wobble adds slow drift and flutter. Changing Time during a repeat bends its pitch.

## Rotary and scanner

Both returns rejoin the main signal before the scanner and rotary stage. Scanner offers Off, Chorus, Vibrato and Both. Intensity sets modulation depth. Select Chorus for subtle stereo widening or Vibrato for pitch movement without the dry signal.

Rotary blends in a two-band cabinet. Speed selects Slow or Fast. The matching knobs set the target rates. Higher Acceleration settings give longer ramps. The low drum takes longer to change speed than the horn. Spread changes the stereo microphone separation. Try Rotary 7, Spread 8 and Acceleration 4, then switch speeds while holding a chord.

## Hardware references

LE-YOTO’s synth engine has its own design. Only four effects target the sound of specific hardware.

| Effect | Hardware reference | What to listen for |
|---|---|---|
| Stereo spring | **AKG BX 20** | A quick response followed by a dense, warm tail |
| Tape echo | **Watkins Shadow Echo** | Unevenly spaced repeats that darken and drift |
| Stereo chorus | **Roland SDD-320 Dimension D** | A wider stereo image with subtle pitch movement |
| Rotary cabinet | **Leslie Model 950** | The horn and bass drum changing speed at different rates |

These are digital interpretations built for LE-YOTO. They have not been calibrated against individual hardware units. The tube drive and vibrato are LE-YOTO designs.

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

LE-YOTO uses bilinear interpolation between up to four neighboring slots. It blends synth parameters and pin strengths for each playing voice. With no pulls, Amount sets the balance between the base and field. Pulls also raise the field contribution. Glide smooths changes in short processing blocks with a time constant from 12 to 812 ms. Extreme tuning differences can create audible pitch sweeps. The public guide illustrates the field offline. The Schwung remote controls the instrument directly.

## Motion

Morph at 0 is low-pass, 5 is band-pass and 10 is high-pass. Try Morph 3, LFO Rate 5 and LFO Depth 2 with a resonant patch. Rate spans 0.03–15.36 Hz. Depth sweeps up to 4.5 octaves either way. Only signals routed through H reach this filter.

Drift detunes the three oscillators slowly. Sub adds a sine one octave below the key and Fifth adds a sine a perfect fifth above. Fold reflects waveform peaks for extra harmonics. Width offsets a delayed signal in opposite directions across the stereo pair. These effects are neutral on preset load.

## Matrix and envelope

Select Row 1–16 and Column 1–16 (A–P), then Pin. Use 0 to clear, 1 for red, 2 for green and 3 for white. Their gains are 0, 1, 0.69 and 0.19. Both source red tolerances map to red. Stick X and Y are centered at 5 and are separate from the variation field.

Rows 1–7 carry output returns, oscillator 1, oscillator 2, oscillator 3 square, oscillator 3 triangle and noise. Rows 8–14 carry pitch, velocity, filter, contour, shaped signal, ring product and reverb. Rows 15 and 16 assign joystick controls.

A/C feed outputs. D feeds the envelope. E and F multiply. G feeds the spring model. H feeds the filter. I/J/K control pitch. L/M/N control decay, spring mix and cutoff. O/P affect output levels. Direct outputs can drone. Use low levels when patching feedback.

On Sine reference (801), clear D3 and set H3 red. D10 already feeds the filtered return to the envelope. Lower cutoff and try the Motion page. Repeat at 10 waits for another key. Lower values cycle while held.

## Current limits

The bank importer preserves source settings in factory.json. LE-YOTO uses the controls it supports and supplies its own effects. Imported arpeggiator, studio effects, alternate routing charts and meter settings are inactive. Some patches drive the output limiter. Tests cover native renders and state, with device performance and host recall still unverified.
