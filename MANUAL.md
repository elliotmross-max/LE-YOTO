# LE-YOTO • 0.8.0 player manual

## First sound

Keep module.json, dsp.so, help.json and web_ui.html together in the le-yoto folder. Load LE-YOTO as a Schwung sound generator and start at low monitor volume. The first sound is Rung Bass. Pick the voice mode before playing. Changing modes clears notes and effect tails.

Move and Schwung Remote share **48 controls on six pages**. Preset browsing and Panic are separate commands. The remote HOLD and ARP buttons mirror the Arpeggiator page. Open the synth panel for the active slot in Schwung Manager and wait for “Schwung linked.”

| Page | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| Voice | Voices | Wave 1 | Wave 2 | Wave 3 | Cutoff | Response | Attack | Decay |
| Variations | Shape | Dark | Focus | Contour | Pulse | Stack | Grit | Space |
| Arpeggiator | Hold | Arp | Order | Rate | Octaves | Gate | Swing | Morph Time |
| Rhythm | Clock | Meter | Pulse A | Pulse B | Offset | Walk | Meet | Stride |
| Master | Drive | Bias | Parallel | Squash | Timing | Big Air | Poles | Cabinet |
| Returns | Tank | Tape | Feedback | Rotary | Speed | Scanner | Intensity | Volume |

## Remote editor on iPad and desktop

Join the same network as Move and open `http://move.local:7700/remote-ui` in a browser. Pick the slot that holds LE-YOTO.

- **Landscape** shows the six page buttons in one row. On Variations the XY field sits beside the eight sliders.
- **Portrait and Split View** stack the field above the sliders. Narrow windows use two columns of controls.
- **Touch** targets are at least 44 points. One finger drives the XY field and a second finger is ignored until the first lifts.
- **Base sound** clears all eight pulls in one tap.

## Two sound banks

The public build ships 800 original programs, 40 in each of 20 categories, from Bass to Stab. A personal build made with the import scripts has different sounds under the same program numbers. Program 000 and programs 801–805 are the same in both.

## Try five against three in 7/8

1. Choose program 803, Low sweep. Set Attack to 0 and Decay to 1.5. Enable Hold, play a chord and release the keys.
2. Enable Arp. Choose Weave under Clock and start Move’s transport. Set Meter to 7/8, Pulse A to 5 and Pulse B to 3.
3. Set Offset to 2, Walk to 1 and Stride to 2. The second rhythm now moves forward a clock tick per cycle. Every B hit advances the pitch sequence by two places.
4. Set Offset and Walk to zero and switch Meet from Merge to Hollow. The downbeat disappears where the two lanes meet. Choose Only to isolate those collisions.
5. Turn off Arp to hear the held chord in the selected voice mode. Turn off Hold to release it. Panic clears sounding and latched notes and return tails.

**Hold feeds Arp.** It remembers note order and velocity. Release every physical key before playing a replacement chord. Hold and Arp settings survive preset changes. Notes themselves are never saved. This routing is internal and does not transmit MIDI to other tracks.

### Clock and rhythm

- **Free** starts immediately at host tempo, falling back to 120 BPM. **Move** follows transport position at the selected Rate. **Weave** uses the same transport but replaces Rate with two evenly divided pulse trains. Move and Weave wait when beat position is unavailable or transport stops. Use Free on older hosts.
- **Meter** sets a repeating cycle of 4/4 or 3, 5, 7, 9, 11, 13 or 15 eighth notes. It leaves the project meter unchanged. A 7/8 cycle rolls across 4/4 bar lines. The host beat grid sets timing while pitch order starts with the chord.
- **Pulse A** sets 1–16 hits per cycle. **Pulse B** sets 0–16. Zero disables B. **Offset** moves B by ±12 clock ticks. **Walk** adds up to ±6 ticks per cycle. Each tick lasts 1/24 of a quarter note. The phase wraps within B’s pulse spacing.
- **Meet** handles simultaneous pulses. Merge triggers once. Hollow skips coincidences. Accent adds up to 32 velocity units. Only plays coincidences alone. Some settings intentionally produce silence.
- **Stride** advances 1–8 pitch positions after B fires. It also applies to a merged hit. Try 3 with four held notes.
- **Order** offers Up, Down, Up down, Played and Random. **Octaves** spans 1–4. **Gate** sets note-on length from 5% to 95% of a pulse interval. Envelope release can linger after note-off. **Swing** delays alternate hits. **Morph Time** sets how fast tone changes during preset changes and XY movement, with a 12–812 ms time constant. Pitch never slides.

## Voice and variations

MONO follows the most recent held key. DUO plays two independent voices. PARA shares one filter and envelope among up to eight pitches. POLY gives eight notes independent envelopes and filters. DUO and POLY reclaim released voices first, then steal the oldest held voice.

Each oscillator offers its preset blend and 65 additional waves. A new waveform uses the existing oscillator level, so it can be silent if the patch disables that oscillator. Cutoff and Response affect the filter path. Attack and Decay shape the envelope path. Routing, waveform levels and other internal settings come from the patch bank.

The eight **Variations** knobs are macros. Each changes several things about the sound you are playing, in real time. At zero a knob does nothing.

| Knob | Name | What it changes |
|---|---|---|
| A | Shape | Scans all three oscillators through 32 waveforms |
| B | Dark | Closes a low-pass filter that follows the keyboard |
| C | Focus | Pushes a resonant band up through the vowel range |
| D | Contour | Swells each note in and lengthens the tail |
| E | Pulse | Tremolo and left-right movement, faster as you turn |
| F | Stack | Adds an octave below, then a fifth and an octave above |
| G | Grit | Wavefolding, breath noise and extra drive |
| H | Space | Stereo width, spring reverb, then tape echo |

No knob bends or glides the pitch. Knobs combine, and the remote XY pad blends the four nearest. **Morph Time** sets how fast they respond. Selecting a preset resets them to zero.

Program 000 is silent initialization. Programs 001–800 are the sound bank. Programs 801–805 are test sounds. A build writes a presets.csv that maps names to IDs (public/presets.csv for the public bank). Saved states from 0.4 load with neutral circuit additions. The current interface replaces the earlier manual matrix editor with preset routing and the variation field.

## Master and returns

The signal runs through the returns, the rotary cabinet, the speaker cabinet, the saturator, the compressor and a limiter.

**Drive** pushes a pentode and triode pair, with a transformer ahead of it. The level stays roughly matched as you turn it up, and above 6 a boost stage pushes more of the top end into the tubes. **Bias** sets the operating point: low is hotter and richer, high is darker and leaner. **Parallel** adds harmonics generated from the upper range alongside the main path. These follow the published behavior of the Black Box HG-2 and the elysia phil's cascade.

**Squash** is a three-band FET compressor after the Drawmer 1973, with gentle 6 dB per octave splits near 190 Hz and 3.2 kHz. It has a soft knee and no ratio control, so it works harder as the level rises. One knob moves all three thresholds and adds makeup gain. At 0 it does not compress.

| Timing | Attack | Release |
|---|---|---|
| Snap | 0.4 ms | 80 ms |
| Punch | 8 ms | 300 ms |
| Smooth | 30 ms | 1 s |
| Auto Fast, Auto Mid, Auto Slow | 2, 10, 40 ms | Program dependent |

**Big Air** selects Off, Big, Air or Both. Big keeps deep bass out of the low detector. Air restores top end in proportion to how hard the high band is working.

**Tank** sends to a damped stereo spring network. **Tape** sends to three unevenly spaced echo heads. **Feedback** controls repeat persistence. **Scanner** selects Off, Chorus, Vibrato or Both. **Intensity** controls modulation. **Volume** adjusts the voice level before the returns.

**Rotary** blends in the rotating speaker: a mono tube amplifier, an 800 Hz split, a horn and a drum turning opposite ways, and two microphones. **Speed** picks chorale (horn 48 rpm, drum 40) or tremolo (about 400 and 340). The horn gets up to speed in about a second. The drum takes several.

**Poles** moves from the two-pole filter toward a four-stage feedback filter. **Cabinet** selects Direct, Combo, Open back or Studio.

The Heat, Triode, Power, Sag, Iron and Mic knobs from 0.6 are gone. Sets saved with them load with the new defaults.

Try Drive 6, Parallel 4, Squash 6 with Auto Mid, and Rotary 8. Flip Speed while a chord is held.

## Test limits

The ARM64 renderer has run on Move in a temporary standalone test. The installed host, live transport, simultaneous modules and remote connection still need an integrated session. The output soft limiter reduces peaks but cannot prevent overload in later effects. [Performance notes](TESTS.md)
