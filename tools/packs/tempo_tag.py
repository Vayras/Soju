"""Tag a built pack's loops with their tempo, length in beats and hit positions, so soju can lock them to the host.

    python3 tools/packs/tempo_tag.py "<pack folder>" [--dry]

A zone is treated as a loop when its patch is a loop/break category (or the zone loops over most of its length)
and its length lands on a whole number of beats at a tempo inside the patch's tempo hint (from the patch or pack
name, e.g. 'Breaks 170', 'Loops 53-78 BPM'), or 60-190 BPM without a hint. Drum-like loops get slice points
(transient-preserving stretch); smooth ones are left to the granular stretcher."""
import json, math, os, re, sys
import numpy as np, soundfile as sf
sys.path.insert(0, os.path.dirname(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
import segment as G

LOOP_CATS = re.compile(r'break|loop|construction|groove set|sequence', re.I)


def hint_range(*texts):
    for t in texts:
        if not t: continue
        m = re.search(r'(\d{2,3})\s*-\s*(\d{2,3})', t)
        if m:
            a, b = int(m.group(1)), int(m.group(2))
            if 40 <= a < b <= 400: return a * 0.97, b * 1.03
        for m in re.finditer(r'(?<![\d.])(\d{2,3})(?![\d.])', t):
            v = int(m.group(1))
            if 45 <= v <= 200: return v * 0.97, v * 1.03
    return None


def choose(dur, onset_bpm, rng):
    lo, hi = rng or (60, 190)
    best = None
    for b in (1, 2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 64):
        bpm = 60.0 * b / dur
        if not (lo <= bpm <= hi): continue
        pow2 = b in (1, 2, 4, 8, 16, 32, 64)
        score = (0 if pow2 else 0.6) + (abs(math.log2(bpm / onset_bpm)) if onset_bpm else 0)
        score -= 0.1 * math.log2(b)          # prefer whole bars
        if best is None or score < best[0]: best = (score, bpm, b)
    return (best[1], best[2]) if best else (None, None)


def percussive(y, sr):
    m = y.mean(axis=1)
    hop = 256
    e = np.sqrt(np.convolve(m ** 2, np.ones(hop) / hop, 'same')[::hop] + 1e-12)
    d = np.diff(20 * np.log10(e))
    return float((d > 6).sum()) / max(1.0, len(m) / sr)


def main(pack, dry=False):
    pj = json.load(open(os.path.join(pack, 'pack.json')))
    tagged = 0
    for p in pj['patches']:
        loopy = bool(LOOP_CATS.search(p.get('category', '')) or LOOP_CATS.search(p['name']))
        rng = hint_range(p['name'], p.get('category', ''), pj['name'])
        for z in p['zones']:
            for k in ('bpm', 'beats', 'slices'): z.pop(k, None)
            whole_loop = 'loop' in z
            if not (loopy or (whole_loop and z.get('fixed')) or z.get('tempo')): continue
            x, sr = sf.read(os.path.join(pack, z['file']), always_2d=True, dtype='float32')
            st = z.get('start', 0)
            en = z.get('end', 0) or len(x)
            if 'loop' in z: ls, le = z['loop'][0] - st, z['loop'][1] - st
            else: ls, le = 0, en - st - 1
            y = x[st:en]
            seg = y[ls:le + 1]
            dur = len(seg) / sr
            if dur < 0.4: continue
            t = G.tempo(seg, sr, 60, 190) if dur > 1.0 else None
            label = z.get('tempo') or ((rng[0] + rng[1]) / 2 if rng and rng[1] / rng[0] < 1.07 else None)
            zr = (label * 0.95, label * 1.05) if label else rng
            bpm, b = choose(dur, t, zr)
            if bpm is None and label and 'loop' not in z:
                # a groove recorded with its ring-out: whole beats at the labelled tempo, then up to 3/4 of a beat of tail
                nb = dur * label / 60.0
                whole = math.floor(nb + 0.05)
                if whole in (2, 4, 8, 16, 32) and nb - whole <= 0.75:
                    z['bpm'] = round(float(label), 4); z['beats'] = float(whole)
                    if percussive(seg, sr) >= 2.0:
                        z['slices'] = [int(o + st) for o in G.onsets(y[:le + 1], sr, min_gap=0.05)]
                    tagged += 1
                continue
            if bpm is None: continue
            if not (loopy or label or rng):
                # an unlabelled loop outside a loop category: sync it only when its length and its measured beat agree
                if not t or ls > 0: continue
                r = math.log2(bpm / t)
                if abs(r - round(r)) > 0.04 or abs(round(r)) > 1 or b not in (2, 4, 8, 16, 32): continue
            z['bpm'] = round(bpm, 4)
            z['beats'] = round((le + 1) * bpm / 60.0 / sr, 4)
            if percussive(seg, sr) >= 2.0:
                on = G.onsets(y[:le + 1], sr, min_gap=0.05)
                z['slices'] = [int(o + st) for o in on]
            tagged += 1
    print('%-24s %d loop zones tagged' % (pj['name'], tagged))
    if not dry:
        json.dump(pj, open(os.path.join(pack, 'pack.json'), 'w'), indent=1, allow_nan=False)
    return pj


if __name__ == '__main__':
    main(sys.argv[1], '--dry' in sys.argv)
