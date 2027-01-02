"""Original oscillator tables and preset bank for the public build.

Everything here is computed from math and hand-written ranges. No third-party
plug-in, sample or preset file is read. Output goes to public/.
"""
import csv, pathlib, random
import numpy as np

out = pathlib.Path(__file__).parent / 'public'
out.mkdir(exist_ok=True)
t = np.arange(512) / 512


def sources():
    """Six oscillator outputs, three shape positions each."""
    s = np.sin(2 * np.pi * t)
    def pulse(w): return np.where(t < w, 1.0, -1.0)
    def skew(w): return np.where(t < w, 2 * t / w - 1, 1 - 2 * (t - w) / (1 - w))
    sine = [np.sin(2 * np.pi * t + k * s) for k in (-.9, 0, .9)]
    ramp = [skew(.04), skew(.5), skew(.96)]
    square = [pulse(.15), pulse(.5), pulse(.8)]
    tri = [skew(.15), skew(.5), skew(.85)]
    return [sine, ramp, square, tri, square, tri]


def band(x, level):
    h = np.fft.rfft(x)
    h[0] = 0
    h[(128 >> level) + 1:] = 0
    y = np.fft.irfft(h, 512)
    y *= .5 / max(abs(y).max(), 1e-9)
    return np.r_[y, y[0]]


with open(out / 'waves.h', 'w') as f:
    # Frequency at middle C for dial 6 (oscillators 1, 2) and dial 8 (3).
    print('static const float base[]={261.626,261.626,130.813};', file=f)
    print('static const float slope[]={1,1,1};', file=f)
    print('static const float waves[6][3][8][513]={', file=f)
    for source in sources():
        print('{', file=f)
        for shape in source:
            print('{', file=f)
            for level in range(8):
                print('{' + ','.join('%.6g' % v for v in band(shape, level)) + '},', file=f)
            print('},', file=f)
        print('},', file=f)
    print('};', file=f)

# Matrix pin index is row * 16 + column.
def pin(row, col): return row * 16 + col
KEY = [pin(7, 8), pin(7, 9), pin(7, 10)]
OUT = [pin(11, 0), pin(11, 2)]
SPACE = [pin(11, 6), pin(13, 0), pin(13, 2)]
OSC = [pin(2, 3), pin(3, 3), pin(4, 3), pin(5, 3)]
TO_FILTER = [pin(2, 7), pin(3, 7), pin(4, 7), pin(5, 7)]
NOISE_AMP, NOISE_FILTER, FILTER_AMP = pin(6, 3), pin(6, 7), pin(9, 3)
RING = [pin(2, 4), pin(3, 5), pin(12, 3)]
ENV_CUTOFF, VEL_CUTOFF = pin(10, 13), pin(8, 13)
WOBBLE_1, WOBBLE_2 = pin(4, 8), pin(4, 9)
JOY = [pin(14, 13), pin(15, 0)]

# name, adjectives are shared; each category has five nouns, giving 40 names.
ADJ = 'Amber Quiet Hollow Bright Copper Distant Velvet Iron'.split()
CATS = [
    # category, nouns, attack, hold, decay, repeat, cutoff, resonance, traits
    ('Bass', 'Root Floor Keel Stump Anchor', (0, .3), 0, (2, 4), 10, (3.5, 5.5), (2, 6), 'low filter env'),
    ('Pluck', 'Pick Thorn Needle Quill Seed', (0, 0), 0, (1, 2.5), 10, (3, 5), (2, 6), 'filter env'),
    ('Lead', 'Beacon Arrow Crest Flare Spire', (0, 1), 0, (2, 5), 10, (6, 8.5), (2, 5), 'filter wobble'),
    ('Solo String', 'Bow Rosin Gut Fret Reedbow', (2, 3.5), 0, (3, 5), 10, (5.5, 7), (1, 3), 'filter wobble'),
    ('Solo Brass', 'Horn Bell Valve Bugle Mute', (1, 2.5), 0, (3, 4), 10, (3.5, 5), (1, 3), 'filter env'),
    ('Reed', 'Reed Pipe Cane Oboe Bellows', (1, 2), 0, (2.5, 4), 10, (5, 6.5), (3, 5), 'filter pulse'),
    ('Percussion', 'Hide Block Clap Shell Gourd', (0, 0), 0, (.5, 2), 10, (4, 8), (3, 8), 'noise env'),
    ('FX', 'Comet Static Siren Relay Beam', (0, 4), 2, (3, 7), 10, (4, 8), (5, 9), 'ring wobble env'),
    ('Drone', 'Engine Tide Monolith Hum Pylon', (4, 7), 8, (6, 8), 10, (3, 6), (3, 7), 'filter low'),
    ('Sequence', 'Gear Ladder Ticker Loom Wheel', (0, .5), 0, (1, 2), (1, 3), (4, 6), (3, 7), 'filter env'),
    ('Pad', 'Cloud Meadow Canopy Harbor Veil', (4, 6.5), 0, (5, 7), 10, (4.5, 6.5), (1, 3), 'filter space'),
    ('Keys', 'Tine Hammer Manual Clavier Felt', (0, .2), 0, (3, 4.5), 10, (5, 7), (1, 3), 'filter env'),
    ('Bells', 'Chime Carillon Glass Prism Cup', (0, 0), 0, (4, 6), 10, (7, 9), (1, 3), 'ring space'),
    ('Brass', 'Fanfare Section Cornet Tuba Herald', (1, 2), 0, (3, 4.5), 10, (3.5, 5), (1, 4), 'filter env'),
    ('Strings', 'Ensemble Chorale Quartet Silk Weave', (3, 5), 0, (4, 6), 10, (5.5, 7), (1, 2), 'filter space'),
    ('Organ', 'Drawbar Console Nave Vestry Loft', (0, .3), 0, (1, 2), 10, (7, 9), (0, 2), ''),
    ('Choir', 'Chant Vowel Hymn Cantor Chapel', (3, 5), 0, (4, 6), 10, (4, 5.5), (5, 7), 'filter space wobble'),
    ('Atmosphere', 'Fog Aurora Dusk Rain Orbit', (5, 7.5), 2, (6, 8), 10, (4, 7), (3, 7), 'filter space noise'),
    ('Mallets', 'Marimba Vibe Kalimba Xylo Gong', (0, 0), 0, (2, 3.5), 10, (5, 7.5), (1, 4), 'filter env ring'),
    ('Stab', 'Jab Punch Strike Burst Snap', (0, 0), 0, (1, 2), 10, (4, 7), (3, 7), 'filter env'),
]


def patch(cat, rng):
    _, _, attack, hold, decay, repeat, cut, res, traits = cat
    traits = traits.split()
    def u(r): return rng.uniform(*r) if isinstance(r, tuple) else r
    octave = -1 if 'low' in traits else 0
    wide = rng.choice([.006, .01, .016])
    interval = rng.choice([0, 0, -1, 1, 7 / 12])
    v = [
        6 + octave, rng.choice([2, 5, 8]), u((0, 7)), u((0, 7)),
        6 + octave + wide + (interval if interval > 0 else 0), rng.choice([2, 5, 8]), u((0, 6)), u((0, 6)),
        8 + octave + min(interval, 0) - wide, rng.choice([2, 5, 8]), u((0, 5)), u((0, 5)),
        u((2, 6)) if 'noise' in traits else 0, u((2, 8)),
        u((3, 7)) if 'ring' in traits else 0,
        u(cut), u(res),
    ]
    if v[2] + v[3] < 3:
        v[3] = 5
    env = [u(attack), u(hold), u(decay), u(repeat), 0, 0]
    gains = [8, 9, 10, 8, 8]      # filter, env signal, env gate, left, right
    v_all = v + [8] + env + gains + [0, 0, 0, 5, 5]
    pins = [0] * 256
    def put(items, value=1):
        for i in items:
            pins[i] = value
    put(KEY)
    put(OUT)
    if 'filter' in traits:
        put(TO_FILTER[:2])
        put([TO_FILTER[rng.choice([2, 3])]], rng.choice([1, 2]))
        put([FILTER_AMP])
    else:
        put(OSC)
    if 'noise' in traits:
        put([NOISE_FILTER if 'filter' in traits else NOISE_AMP], 2)
    if 'env' in traits:
        put([ENV_CUTOFF], rng.choice([2, 3]) if 'filter' in traits else 3)
    if 'pulse' in traits:
        put([VEL_CUTOFF], 3)
    if 'ring' in traits:
        put(RING, 2)
    if 'wobble' in traits:
        put([rng.choice([WOBBLE_1, WOBBLE_2])], 3)
    if 'space' in traits:
        put(SPACE, 2)
        v_all[23] = u((3, 7))     # spring mix
        v_all[22] = u((3, 7))     # spring length
    put(JOY, 3)
    return v_all, pins


bank = [('Blank Slate', 'Init', [0.0] * 34, [0] * 256)]
for c, cat in enumerate(CATS):
    nouns = cat[1].split()
    for k in range(40):
        rng = random.Random(7000 + c * 100 + k)
        values, pins = patch(cat, rng)
        bank.append((ADJ[k % 8] + ' ' + nouns[k % 5], cat[0], values, pins))
assert len(bank) == 801 and len({b[0] for b in bank}) == 801

with open(out / 'factory.h', 'w') as f, open(out / 'presets.csv', 'w', newline='') as c:
    w = csv.writer(c)
    w.writerow(['ID', 'Category', 'Name'])
    print('static const struct {const char*name;float v[34];unsigned char pins[256];} patches[]={', file=f)
    for i, (name, category, values, pins) in enumerate(bank):
        assert len(values) == 34
        w.writerow([i, category, name])
        print('{"%s",{%s},{%s}},' % (name, ','.join('%.5g' % x for x in values), ','.join(map(str, pins))), file=f)
    print('};', file=f)
print(len(bank), 'programs written to', out)
