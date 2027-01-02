# LE-YOTO • 0.6.0 player manual

## First sound

Keep module.json, dsp.so, help.json and web_ui.html together in the le-yoto folder. Load LE-YOTO as a Schwung sound generator and start at low monitor volume. The first sound is Rung Bass. Pick the voice mode before playing. Changing modes clears notes and effect tails.

Move and Schwung Remote share **48 controls on six pages**. Preset browsing and Panic are separate commands. The remote HOLD and ARP buttons mirror the Arpeggiator page. Open the synth panel for the active slot in Schwung Manager and wait for “Schwung linked.”

| Page | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| Voice | Voices | Wave 1 | Wave 2 | Wave 3 | Cutoff | Response | Attack | Decay |
| Variations | A | B | C | D | E | F | G | H |
| Arpeggiator | Hold | Arp | Order | Rate | Octaves | Gate | Swing | Glide |
| Rhythm | Clock | Meter | Pulse A | Pulse B | Offset | Walk | Meet | Stride |
| Circuit | Heat | Poles | Triode | Power | Sag | Iron | Cabinet | Mic |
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
- **Order** offers Up, Down, Up down, Played and Random. **Octaves** spans 1–4. **Gate** sets note-on length from 5% to 95% of a pulse interval. Envelope release can linger after note-off. **Swing** delays alternate hits. **Glide** smooths patch changes and XY movement, with a 12–812 ms time constant.

## Voice and variations

MONO follows the most recent held key. DUO plays two independent voices. PARA shares one filter and envelope among up to eight pitches. POLY gives eight notes independent envelopes and filters. DUO and POLY reclaim released voices first, then steal the oldest held voice.

Each oscillator offers its preset blend and 65 additional waves. A new waveform uses the existing oscillator level, so it can be silent if the patch disables that oscillator. Cutoff and Response affect the filter path. Attack and Decay shape the envelope path. Routing, waveform levels and other internal settings come from the patch bank.

Each preset seeds eight different sound slots. The top row is A–D and the bottom row E–H. Turn one pull to 10 to reach its sound. Multiple pulls aim the cursor between slots. Up to four neighbors contribute at each location. The remote XY pad writes the same eight controls. Lower all eight to return to the base patch. Selecting a preset assigns another group.

Program 000 is silent initialization. Programs 001–800 are the sound bank. Programs 801–805 are test sounds. A build writes a presets.csv that maps names to IDs (public/presets.csv for the public bank). Saved states from 0.4 load with neutral circuit additions. The current interface replaces the earlier manual matrix editor with preset routing and the variation field.

## Circuit and returns

**Heat** combines gradual warm-up drift with small tracking differences. **Poles** moves from the two-pole filter toward a four-stage feedback filter and increases input saturation. **Triode** adds gain-dependent compression before the envelope and asymmetric tube coloration before both sends.

**Tank** sends to a damped stereo spring network. **Tape** sends to three unevenly spaced echo heads. **Feedback** controls repeat persistence. **Scanner** selects Off, Chorus, Vibrato or Both. **Intensity** controls modulation. **Rotary** blends in the horn and drum. **Speed** switches between two target speeds with different acceleration for each rotor. **Volume** adjusts the voice mix feeding this path.

After the returns, **Power** blends a push-pull output pair. **Sag** lets a loud chord briefly reduce gain across both channels. **Iron** saturates the low-frequency portion of the signal. **Cabinet** selects Direct, Combo, Open back or Studio. Direct bypasses the speaker and microphone. **Mic** moves from a close dynamic sound to a darker ribbon sound with greater distance and early reflections.

Try Heat 4, Poles 6, Triode 5, Power 5, Sag 4, Iron 5, Open back and Mic 3. Bring up Tank 4 and Tape 3. To compare, select the same preset again.

## Test limits

The ARM64 renderer has run on Move in a temporary standalone test. The installed host, live transport, simultaneous modules and remote connection still need an integrated session. The output soft limiter reduces peaks but cannot prevent overload in later effects. [Performance notes](TESTS.md)
