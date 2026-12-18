"""Survey an Akai CD before curating it: one line per distinct program (same-sample variants folded together).

    python3 tools/packs/survey.py <iso> [volume-regex]"""
import os, re, sys
import numpy as np
sys.path.insert(0, os.path.dirname(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
import synclavier as S
from akaifs import AkaiFS


def centroid(x, sr):
    x = x[: int(sr * 1.0)]
    if len(x) < 2048: return 0
    sp = np.abs(np.fft.rfft(x * np.hanning(len(x))))
    f = np.fft.rfftfreq(len(x), 1 / sr)
    return float((sp * f).sum() / max(sp.sum(), 1e-9))


def main():
    iso = sys.argv[1]
    rx = re.compile(sys.argv[2], re.I) if len(sys.argv) > 2 else None
    disc = S.Disc(img=AkaiFS(iso))
    for part in disc.img.parts:
        for vol in part['volumes']:
            if rx and not rx.search(vol['name']): continue
            kept = []
            print(f"[{part['name']}] {vol['name']}")
            for it in vol['items']:
                if it[0] != 'p': continue
                try:
                    zones = S.build_patch(disc, part, vol, [it])
                except Exception as e:
                    print('    !', it[1], e); continue
                if not zones: continue
                sset = frozenset(z.src for z in zones)
                dup = next((k for k in kept if sset == k[0]), None)
                if dup:
                    dup[1].append(it[1]); continue
                kept.append((sset, [it[1]], zones))
            for sset, names, zones in kept:
                lo = min(z.lo for z in zones); hi = max(z.hi for z in zones)
                st = sum(1 for z in zones if z.data.shape[1] == 2)
                lp = sum(1 for z in zones if z.loop)
                dur = np.median([len(z.data) / z.sr for z in zones])
                mid = min(zones, key=lambda z: abs(z.root - 60))
                c = centroid(mid.data.mean(axis=1), mid.sr)
                vl = len({(z.vlo, z.vhi) for z in zones})
                print('    %-14s z=%-3d keys %3d-%-3d st=%-3d loop=%-3d vel=%d dur=%4.1fs bright=%5.0fHz  (+%s)' % (
                    names[0], len(zones), lo, hi, st, lp, vl, dur, c, ', '.join(names[1:])[:70]))


if __name__ == '__main__':
    main()
