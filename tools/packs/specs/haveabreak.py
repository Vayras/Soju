"""Have A Break: Bay B Kane's 1995 jungle breakbeat CD (one of the first). Every track is a break worked over at
~165 BPM: here each one is cut to a two-bar loop (hold a key to keep it rolling, a new key cuts the last) and a
dozen of them are chopped hit-by-hit across the keyboard."""
import glob, os, sys
import numpy as np
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', '..'))
import segment as G
from curate import D, level
from sojupack import SojuPack, Zone

SRC = os.environ.get('HAB', '/root/orbit/src/jungle/hab')
OUT = os.environ.get('PACKS_OUT', '/root/orbit/soju-packs')
BPM = 165.0


def two_bars(path):
    x, sr = G.load(path)
    r = G.regions(x, sr, min_gap=0.35)
    a, b = max(r, key=lambda ab: ab[1] - ab[0])
    on = G.onsets(x[a:a + int(4 * sr)], sr)
    a += on[1] if len(on) > 1 and on[0] == 0 and on[1] < 0.05 * sr else 0
    dur = (b - a) / sr
    bars = max(1, round(dur / (240 / BPM)))
    bar = (b - a) / bars                       # the track's own bar length, from its total running time
    n = int(round(2 * bar))
    return x, sr, a, n


def main():
    pk = SojuPack('Have A Break', '#E0412F', "Bay B Kane, Have A Break (Whitehouse, 1995), sample CD (archive.org/details/bbkhab)",
                  motif='rings')
    tracks = sorted(glob.glob(os.path.join(SRC, 'track*.wav')))
    loopz = []
    cuts = {}
    for i, t in enumerate(tracks):
        x, sr, a, n = two_bars(t)
        y = x[a:a + n].copy()
        f = int(0.0015 * sr)
        y[:f] *= np.linspace(0, 1, f)[:, None]; y[-f:] *= np.linspace(1, 0, f)[:, None]
        cuts[i] = (y, sr)
        loopz.append((i, y, sr))
    half = (len(loopz) + 1) // 2
    for pi, chunk in enumerate((loopz[:half], loopz[half:])):
        zs = []
        for k, (i, y, sr) in enumerate(chunk):
            key = 36 + k
            zs.append(Zone(src=f'hab{i}', data=y, sr=sr, root=key, lo=key, hi=key, fixed=True, group=1,
                           loop=(0, len(y) - 1), xfade=int(0.003 * sr)))
        pk.add_patch(f'Breaks {"I II".split()[pi]} (165)', 'Breaks', zs, gain=level(zs, oneshot=True), velocity=0.3,
                     defaults=D(tone=100, r=0.03, space=4), edge=0)
        print('  Breaks', pi, len(zs))
    # chops: slice twelve of the two-bar loops at their hits
    picks = list(range(0, len(loopz), max(1, len(loopz) // 12)))[:12]
    for ci, i in enumerate(picks):
        y, sr = cuts[i]
        on = [o for o in G.onsets(y, sr, min_gap=0.07) if o < len(y) - int(0.03 * sr)]
        on = on[:32]
        zs = []
        for k, s in enumerate(on):
            e = on[k + 1] if k + 1 < len(on) else len(y)
            key = 36 + k
            zs.append(Zone(src=f'hab{i}', data=y, sr=sr, root=key, lo=key, hi=key, fixed=True, start=int(s), end=int(e)))
        if len(zs) < 6: continue
        # slices share the loop's audio file: start/end pick the hit
        pk.add_patch(f'Chop {ci + 1:02d}', 'Chops', zs, gain=level([Zone(src='x', data=y, sr=sr, root=60)], oneshot=True),
                     velocity=0.5, defaults=D(tone=100, r=0.05, space=6), edge=0, oneshot=True)
        print('  Chop', ci + 1, 'track', i + 1, len(zs), 'slices')
    print(pk.write(OUT), len(pk.patches), 'patches')


if __name__ == '__main__':
    main()
