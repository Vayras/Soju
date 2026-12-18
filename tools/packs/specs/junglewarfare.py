"""Jungle Warfare: Zero-G Jungle Warfare 1, 2 & 3 (1995-97) - the instrument and hit folders: basses, pads, keys,
stabs, kicks, snares, rolls, and the FX and vox. (The thousands of loops are left on the disc.)"""
import glob, os, re, sys
import numpy as np, soundfile as sf
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', '..'))
from curate import D, level, _octave_settle
from sojupack import SojuPack, Zone
from analysis import free_pitch

JW = os.environ.get('JW', '/root/orbit/src/jungle/jw')
OUT = os.environ.get('PACKS_OUT', '/root/orbit/soju-packs')


def load(p):
    x, sr = sf.read(p, always_2d=True, dtype='float32')
    return x[:, :2], sr


def pitched(p):
    x, sr = load(p)
    m, sd, nf = free_pitch(x.mean(axis=1), sr)
    if m is None or sd > 30:
        return Zone(src=p, data=x, sr=sr, root=60), False
    m = _octave_settle(x.mean(axis=1), sr, m)
    r = int(round(m))
    return Zone(src=p, data=x, sr=sr, root=r, tune=round(r - m, 3)), True


def files(folder, pat='*.wav'):
    return sorted(glob.glob(os.path.join(JW, folder, pat)))


def bank_of(paths, first=36, limit=60, group=0):
    zs = []
    for p in paths[:limit]:
        x, sr = load(p)
        k = first + len(zs)
        zs.append(Zone(src=p, data=x, sr=sr, root=k, lo=k, hi=k, fixed=True, group=group))
    return zs


def nice(p):
    n = os.path.splitext(os.path.basename(p))[0]
    n = re.sub(r'\s*\(JW\d\)', '', n).strip()
    return n


def main():
    pk = SojuPack('Jungle Warfare', '#7BD148', "Zero-G Jungle Warfare 1, 2 & 3 (archive.org/details/s1gblwhrecrsx3klphga)", motif='rings')
    seen = set()

    def add(name, cat, zs, d, oneshot=False, edge=24):
        if not zs: return
        base = name; i = 2
        while name in seen: name = f'{base} {i}'; i += 1
        seen.add(name)
        pk.add_patch(name, cat, zs, gain=level(zs, oneshot=oneshot), defaults=d, edge=0 if oneshot else edge, oneshot=oneshot)

    names_done = set()

    def singles(folder, cat, d, limit=None):
        n = 0
        for p in files(folder):
            key = nice(p).lower()
            if key in names_done or re.search(r'lick|loop|chord lp|rhodes c\d', key): continue
            names_done.add(key)
            z, ok = pitched(p)
            if not ok: continue
            add(nice(p), cat, [z], d); n += 1
            if limit and n >= limit: break
        print('  %-36s %d' % (folder, n))

    B = D(tone=80, r=0.2, space=4)
    singles('VOL 1/Instruments/Basses', 'Basses', B)
    singles('VOL 2/Instruments/Basses', 'Basses', B, limit=10)
    singles('VOL 3/Instruments/Basses', 'Basses', B, limit=10)
    P = D(tone=82, a=0.4, r=2.6, motion=18, echo=12, space=48)
    singles('VOL 1/Instruments/Pads', 'Pads', P, limit=14)
    singles('VOL 2/Instruments/Pads', 'Pads', P, limit=8)
    singles('VOL 3/Instruments/Pads', 'Pads', P, limit=8)
    K = D(tone=86, r=0.8, motion=16, echo=14, space=30)
    rh = []
    for p in files('VOL 1/Instruments/Rhodes'):
        z, ok = pitched(p)
        if ok: rh.append(z)
    rh.sort(key=lambda z: z.root)
    for i, z in enumerate(rh):
        z.lo = 0 if i == 0 else (rh[i - 1].root + z.root) // 2 + 1
        z.hi = 127 if i == len(rh) - 1 else (z.root + rh[i + 1].root) // 2
    add('Jungle Rhodes', 'Electric Pianos', rh, K)
    print('  rhodes roots', [z.root for z in rh])
    singles('VOL 2/Instruments/Keys', 'Keys', K, limit=8)
    singles('VOL 3/Instruments/Keys', 'Keys', K, limit=8)
    singles('VOL 2/Instruments/Strings & Things', 'Strings', D(tone=84, a=0.15, r=1.6, motion=10, echo=10, space=42))
    singles('VOL 3/Instruments/Strings & Things', 'Strings', D(tone=84, a=0.15, r=1.6, motion=10, echo=10, space=42))
    singles('VOL 2/Instruments/Guitars', 'Guitars', D(tone=86, r=0.8, echo=16, space=30))

    O = dict(oneshot=True)
    add('Stabs + Notes', 'Stabs', bank_of(files('VOL 1/Instruments/Sampled Notes')), D(r=0.3, echo=16, space=24), **O)
    add('Kicks', 'Kits', bank_of(files('VOL 2/Percussion Hits/Kicks')), D(r=0.1, space=4), **O)
    add('Snares', 'Kits', bank_of(files('VOL 2/Percussion Hits/Snares')), D(r=0.1, space=10), **O)
    add('Percussion I', 'Kits', bank_of(files('VOL 1/Pecussion Hits')), D(r=0.1, space=10), **O)
    add('Percussion II', 'Kits', bank_of(files('VOL 2/Percussion Hits/Mixed Percussion') + files('VOL 3/Percussion Hits/Mixed Percussion')),
        D(r=0.1, space=10), **O)
    add('Break Hits', 'Kits', bank_of(files('VOL 2/Percussion Hits/Drum Loop Hits') + files('VOL 3/Percussion Hits/Drum Loop Hits')),
        D(r=0.1, space=8), **O)
    add('Drum Rolls', 'Breaks', bank_of(files('VOL 1/Drum Rolls') + files('VOL 2/Drum Rolls') + files('VOL 3/Drum Rolls'), group=1),
        D(r=0.05, space=8), **O)
    add('Special FX', 'FX', bank_of(files('VOL 1/Instruments/Special FX')), D(r=0.4, echo=14, space=28), **O)
    add('FX', 'FX', bank_of(files('VOL 2/Instruments/FX') + files('VOL 3/Instruments/FX')), D(r=0.4, echo=14, space=28), **O)
    add('Ambient', 'Atmospheres', bank_of(files('VOL 2/Instruments/Ambient') + files('VOL 3/Instruments/Ambient')),
        D(r=1.0, echo=12, space=40), **O)
    add('Vox FX', 'Voices', bank_of(files('VOL 1/Instruments/Vox FX')), D(r=0.4, echo=18, space=28), **O)
    print(pk.write(OUT), len(pk.patches), 'patches')


if __name__ == '__main__':
    main()
