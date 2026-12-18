"""Sounds of Old: Analogue Solutions' 1996 sampling CD of vintage drum machines and analog synths, cut up from the
CD's long WAV tracks: drum kits from the 'Sounds' tracks, playable multisamples (TB-303 with velocity = filter,
OSCar, Wasp, Alpha Juno, VP-330), machine loops and the Speak & Spell."""
import glob, os, sys
import numpy as np
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', '..'))
import segment as G
from curate import D, level
from sojupack import SojuPack
import synclavier as S

SRC = os.environ.get('SOO', '/root/orbit/src/soo')
OUT = os.environ.get('PACKS_OUT', '/root/orbit/soju-packs')


def T(n):
    hit = glob.glob(os.path.join(SRC, f'{n:02d} - *.wav'))
    return hit[0]


def kit(tracks, first=36, limit=None, **kw):
    zs = []
    for t in tracks:
        for z in G.hits(T(t), first=first + len(zs), src_tag=f'soo{t}', **kw):
            zs.append(z)
    return zs[:limit] if limit else zs


def centroid(z):
    x = z.data.mean(axis=1)[: int(z.sr * 0.6)]
    sp = np.abs(np.fft.rfft(x * np.hanning(len(x)))); f = np.fft.rfftfreq(len(x), 1 / z.sr)
    return float((sp * f).sum() / max(sp.sum(), 1e-9))


def velocity_layers(track, n=5, notes=(26, 32, 38, 44, 50)):
    """A recording that repeats the same note set at many filter settings -> n velocity layers, dark to bright."""
    groups = [g for g in G.multisample(T(track), groups=True, loop=False) if [z.root for z in g] == list(notes)]
    groups.sort(key=lambda g: np.mean([centroid(z) for z in g]))
    picks = [groups[int(round(i * (len(groups) - 1) / (n - 1)))] for i in range(n)]
    zs = []
    for li, g in enumerate(picks):
        vlo = int(round(li * 128 / n)); vhi = int(round((li + 1) * 128 / n)) - 1
        for z in g:
            z.vlo, z.vhi = vlo, vhi
            zs.append(z)
    return zs


def loops(tracks, limit=48):
    zs = []
    for t in tracks:
        x, sr = G.load(T(t))
        for a, b in G.regions(x, sr, min_gap=0.25):
            if (b - a) / sr < 0.8: continue
            k = 36 + len(zs)
            from sojupack import Zone
            zs.append(Zone(src=f'soo{t}#{a}', data=G._tail_fade(x[a:b].copy(), sr), sr=sr, root=k, lo=k, hi=k, fixed=True, group=1))
            if len(zs) >= limit: return zs
    return zs


def main():
    pk = SojuPack('Sounds of Old', '#F2A03D', 'Analogue Solutions, Sounds Of Old sampling CD, 1996 (archive.org/details/84-synthesizers-roland-tb-303-m-s-sawtooth)',
                  motif='drawbars')

    def add(name, cat, zones, defaults, oneshot=False, velocity=None, edge=18):
        if not zones: print('  (empty)', name); return
        pk.add_patch(name, cat, zones, gain=level(zones, oneshot=oneshot), velocity=velocity, defaults=defaults,
                     edge=0 if oneshot else edge, oneshot=oneshot)
        print('  %-24s %-12s zones=%d' % (name, cat, len(zones)))

    # --- drum machines (one hit per key, in the order the CD plays them)
    K = D(r=0.15, space=8)
    for name, tracks in [('TR-808', [43, 44]), ('TR-909', [45, 46]), ('TR-606', [36]), ('TR-707', [38]), ('CR-78', [32]),
                         ('CR-8000', [34]), ('TR-77', [40]), ('LinnDrum', [14, 15]), ('Oberheim DX', [26]),
                         ('Drumtraks', [49]), ('KPR-77', [12, 13]), ('DR-110 + DR-55', [5, 7]), ('Syncussion SY-1', [28, 29]),
                         ('MDCU-1', [20, 21]), ('Drumulator', [8]), ('Simmons SDS-V', [50]), ('Dr Pad', [2, 3]),
                         ('SR-88 + Welson + Stix', [52, 54, 53]), ('Frontline X2', [10])]:
        add(name, 'Drum Machines', kit(tracks, limit=60), K, oneshot=True)
    add('Music Percussion Computer', 'Drum Machines', kit([22, 23], limit=72), K, oneshot=True)

    # --- playable synths
    add('TB-303 Saw', 'Basses', velocity_layers(84), D(tone=100, r=0.12, echo=10, space=6), velocity=0.0)
    add('TB-303 Square', 'Basses', velocity_layers(86), D(tone=100, r=0.12, echo=10, space=6), velocity=0.0)
    oscar = G.multisample(T(77), groups=True) + G.multisample(T(78), groups=True)
    for i, g in enumerate([g for g in oscar if len(g) >= 5][:4]):
        add(f'OSCar {"I II III IV".split()[i]}', 'Synths', g, D(tone=88, r=0.5, motion=8, echo=14, space=24))
    wasp = G.multisample(T(55), groups=True) + G.multisample(T(56), groups=True)
    for i, g in enumerate([g for g in wasp if len(g) >= 5][:3]):
        add(f'Wasp {"I II III".split()[i]}', 'Synths', g, D(tone=86, r=0.4, echo=16, space=22))
    add('Alpha Juno', 'Synths', G.multisample(T(79)), D(tone=88, a=0.05, r=1.2, motion=14, echo=12, space=34))
    for i, t in enumerate((87, 88, 89)):
        add(f'VP-330 {"I II III".split()[i]}', 'Strings', G.multisample(T(t)), D(tone=84, a=0.2, r=1.8, motion=24, echo=8, space=46))

    # --- synth sounds as one-shot banks
    S1 = D(r=0.3, echo=14, space=24)
    for name, tracks in [('MS-20 Sounds', [66]), ('Micromoog Sounds', [70]), ('PS-3300 Sounds', [67, 68]),
                         ('Cat + SH-101 Sounds', [75, 82, 83]), ('Wasp Noises', [57]), ('Electrocomp Percussion', [59]),
                         ('EMS AKS Sounds', [60, 63])]:
        add(name, 'Synth Sounds', kit(tracks, limit=60), S1, oneshot=True)

    # --- loops (hold-free, one per key, a new one cuts the last)
    L = D(r=0.05, space=6)
    add('Drum Machine Loops I', 'Loops', loops([41, 42, 35, 37, 39, 30, 31, 33]), L, oneshot=True)
    add('Drum Machine Loops II', 'Loops', loops([4, 6, 9, 11, 16, 17, 19, 24, 25, 27, 47, 48, 51]), L, oneshot=True)
    add('Synth Loops I', 'Loops', loops([80, 81, 64, 65, 69, 71]), L, oneshot=True)
    add('Synth Loops II', 'Loops', loops([72, 73, 74, 76, 90, 91, 58, 61, 62]), L, oneshot=True)

    # --- Speak & Spell
    add('Speak + Spell Letters', 'Voices', kit([92], limit=26), D(r=0.2, echo=12, space=18), oneshot=True)
    add('Speak + Spell Words', 'Voices', kit([94, 95, 93], limit=60), D(r=0.2, echo=12, space=18), oneshot=True)

    print(pk.write(OUT), len(pk.patches), 'patches')


if __name__ == '__main__':
    main()
