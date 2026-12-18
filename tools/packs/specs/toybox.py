"""Toybox: circuit-bent thrift-store toys (Circuit Bent Toy Samples and Sound Effects Vol. 2, archive.org/details/CBTSVOL2).
Toy keyboards sampled key by key, the 'Alien' voice, and a kit of bent drums, lasers and toy voices."""
import glob, os, sys
import numpy as np, soundfile as sf
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', '..'))
import segment as G
from curate import D, level
from sojupack import SojuPack, Zone
from analysis import free_pitch

SRC = os.environ.get('TOYS', '/root/orbit/src/toys/Vol2')
OUT = os.environ.get('PACKS_OUT', '/root/orbit/soju-packs')


def merged_multisample(path):
    groups = G.multisample(path, groups=True, loop=True, regions_kw=dict(min_gap=0.08))
    best = {}
    for g in groups:
        for z in g:
            if z.root not in best or len(z.data) > len(best[z.root].data): best[z.root] = z
    keys = sorted(best)
    for i, k in enumerate(keys):
        z = best[k]
        z.lo = 0 if i == 0 else (keys[i - 1] + k) // 2 + 1
        z.hi = 127 if i == len(keys) - 1 else (k + keys[i + 1]) // 2
    return [best[k] for k in keys]


def from_files(files):
    zs = []
    for p in files:
        x, sr = sf.read(p, always_2d=True, dtype='float32')
        m, sd, nf = free_pitch(x.mean(axis=1), sr)
        if m is None: continue
        zs.append(Zone(src=p, data=x, sr=sr, root=int(round(m)), tune=round(int(round(m)) - m, 3)))
    zs.sort(key=lambda z: z.root)
    uniq = {}
    for z in zs: uniq.setdefault(z.root, z)
    keys = sorted(uniq)
    for i, k in enumerate(keys):
        z = uniq[k]
        z.lo = 0 if i == 0 else (keys[i - 1] + k) // 2 + 1
        z.hi = 127 if i == len(keys) - 1 else (k + keys[i + 1]) // 2
    return [uniq[k] for k in keys]


def main():
    pk = SojuPack('Toybox', '#FF7EB6', 'Circuit Bent Toy Samples and Sound Effects Vol. 2 by horseglu (archive.org/details/CBTSVOL2)', motif='keys')

    def add(name, cat, zs, d, oneshot=False):
        pk.add_patch(name, cat, zs, gain=level(zs, oneshot=oneshot), defaults=d, edge=0 if oneshot else 24, oneshot=oneshot)
        print('  %-20s %d zones' % (name, len(zs)), [z.root for z in zs][:30])

    add('Alien', 'Voices', from_files(sorted(glob.glob(f'{SRC}/soundfont/Alien/Alien [A-G]*.wav'))), D(tone=90, r=0.4, echo=18, space=26))
    for f, n, c in [('Piano (White,Black).wav', 'Toy Piano', 'Keys'), ('Saxophone (White,Black).wav', 'Toy Sax', 'Leads'),
                    ('Steel_Drum(White,Black).wav', 'Toy Steel Drum', 'Mallets'), ('Trombone(White,Black).wav', 'Toy Trombone', 'Brass'),
                    ('Violin (White,Black).wav', 'Toy Violin', 'Strings')]:
        zs = merged_multisample(os.path.join(SRC, 'soundfont', f))
        if len(zs) >= 4: add(n, c, zs, D(tone=92, r=0.5, motion=8, echo=16, space=24))
    kit = []
    for p in sorted(glob.glob(f'{SRC}/Drum/*.wav')) + sorted(glob.glob(f'{SRC}/Oneshots/*.wav')) + \
             sorted(glob.glob(f'{SRC}/SFX/*.wav')) + sorted(glob.glob(f'{SRC}/VOX/*.wav')):
        x, sr = sf.read(p, always_2d=True, dtype='float32')
        k = 36 + len(kit)
        kit.append(Zone(src=p, data=x, sr=sr, root=k, lo=k, hi=k, fixed=True))
    add('Bent Kit', 'Kits', kit, D(r=0.3, echo=12, space=16), oneshot=True)
    print(pk.write(OUT), len(pk.patches), 'patches')


if __name__ == '__main__':
    main()
