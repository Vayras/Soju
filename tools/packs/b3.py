"""B3 Organ pack: Best Service "Barbara Dennerlein B3" (archive.org item best-service-barbara-dennerlein-b-3).
Every key C1-C6 is sampled per registration. The notes have no loops, so we find seamless loops by period search."""
import glob, math, os, re, sys
from concurrent.futures import ProcessPoolExecutor
import numpy as np, soundfile as sf
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from sojupack import SojuPack, Zone
from analysis import name_to_midi, rms_db, detect_pitch

SRC = os.environ.get('B3_SRC', '/root/orbit/src/b3')
OUT = os.environ.get('PACKS_OUT', '/root/orbit/soju-packs')

# registration -> (patch name, category, sustained?)
REG = {
    '888000000 without Percussion': ('Jazz 888', 'Organs', True),
    '888800000 without Percussion': ('Full 8888', 'Organs', True),
    '888888888 without Percussion': ('All Stops', 'Organs', True),
    '888000800 without Percussion': ('Bright 808', 'Organs', True),
    '888080000 2nd Percussion': ('Gospel Perc', 'Organs', True),
    '888000000 2nd Percussion + Vibrato': ('Jimmy Vibrato', 'Organs', True),
    '888008000 2nd Percussion + Vibrato': ('Soul Vibrato', 'Organs', True),
    '888800000 2nd Percussion + Leslie slow': ('Leslie Slow', 'Leslie', True),
    '864323468 + Leslies fast': ('Leslie Fast', 'Leslie', True),
    '2nd Percussion normal': ('Perc 2nd', 'Percussion', False),
    '3rd Percussion soft': ('Perc 3rd Soft', 'Percussion', False),
    'B3 Rockorgan': ('Rock Organ', 'Organs', True),
    'B3 Bass 80': ('Organ Bass 80', 'Organ Bass', True),
    'B3 Bass 88': ('Organ Bass 88', 'Organ Bass', True),
}


def moving(x, sr):
    """dB the level rises above its settled value after the attack (rotary/tremolo movement in the recording)."""
    m = x.mean(axis=1); w = int(0.05 * sr)
    env = 20 * np.log10(np.sqrt(np.convolve(m ** 2, np.ones(w) / w, 'valid'))[::w] + 1e-9)
    n = len(env); tail = np.median(env[int(n * 0.6):int(n * 0.9)])
    return float(env[2:int(n * 0.6)].max() - tail)


def long_loop(x, sr, f0):
    """Loop most of the recording so its movement cycles slowly; end matched by correlation."""
    mono = x.mean(axis=1).astype(np.float64); n = len(mono); per = sr / f0
    win = int(max(256, per * 2)); best = None
    for s in np.linspace(0.30 * sr, 0.45 * sr, 8).astype(int):
        tpl = mono[s - win:s + win]
        for e0 in np.linspace(0.86 * n, 0.92 * n, 5).astype(int):
            lo_, hi_ = int(e0 - per), int(e0 + per)
            if hi_ + win >= n: continue
            reg = mono[lo_ - win:hi_ + win]
            c = np.correlate(reg, tpl, mode='valid'); e2 = np.convolve(reg * reg, np.ones(len(tpl)), mode='valid')
            ssd = e2 - 2 * c + np.dot(tpl, tpl); j = int(np.argmin(ssd))
            sc = float(np.sqrt(max(ssd[j], 0) / len(tpl)) / (np.sqrt(np.dot(tpl, tpl) / len(tpl)) + 1e-9))
            if best is None or sc < best[2]: best = (int(s), int(lo_ + j - 1), sc)
    return best


def best_loop(x, sr, f0, leslie):
    """Pick a loop in the steady part. Organ tone repeats at the 16' period (f0 here), so lengths are whole
    periods; for each candidate start we cross-correlate to find the best-matching end within +-1 period."""
    mono = x.mean(axis=1).astype(np.float64)
    n = len(mono)
    per = sr / f0
    a, b = int(0.40 * n), int(0.95 * n)
    target = (0.9 if leslie else 0.30) * sr
    win = int(max(256, per * 2))
    best = None
    for L in np.linspace(target * 0.8, min(target * 1.25, (b - a) * 0.8), 7):
        L = max(per * 2, round(L / per) * per)
        for s in np.linspace(a + win, b - L - per - win - 2, 16).astype(int):
            if s - win < 0: continue
            tpl = mono[s - win:s + win]
            e0 = int(s + L)
            lo_, hi_ = int(e0 - per), int(e0 + per)
            if lo_ - win < 0 or hi_ + win >= n: continue
            reg = mono[lo_ - win:hi_ + win]
            # sum of squared differences for every end position, via correlation
            c = np.correlate(reg, tpl, mode='valid')
            e2 = np.convolve(reg * reg, np.ones(len(tpl)), mode='valid')
            ssd = e2 - 2 * c + np.dot(tpl, tpl)
            j = int(np.argmin(ssd))
            sc = float(np.sqrt(max(ssd[j], 0) / len(tpl)) / (np.sqrt(np.dot(tpl, tpl) / len(tpl)) + 1e-9))
            e = lo_ + j
            if best is None or sc < best[2]:
                best = (int(s), int(e - 1), sc)
    return best


def note_of(fn):
    m = re.search(r' - ([A-G]#?\d)\.wav$', fn)
    return name_to_midi(m.group(1)) if m else None


def process(args):
    f, sustained, leslie = args
    x, sr = sf.read(f, always_2d=True, dtype='float32')
    root = note_of(os.path.basename(f))
    m, ap = detect_pitch(x.mean(axis=1), sr, root, start=0.4, dur=0.5)
    lead = 0
    nz = np.nonzero(np.abs(x).max(axis=1) > 10 ** (-50 / 20))[0]
    if len(nz): lead = int(max(0, nz[0] - 0.002 * sr))
    loop = None
    if sustained:
        f16 = 440 * 2 ** ((root - 12 - 69) / 12)
        mv = moving(x, sr)
        lp = long_loop(x, sr, f16) if (mv > 2.0 or leslie) else best_loop(x, sr, f16, leslie)
        if lp: loop = (lp[0], lp[1], lp[2], mv > 2.0 or leslie)
    seg = x[int(0.3 * sr):int(1.5 * sr)]
    return dict(f=f, root=root, detected=m, ap=ap, start=lead, loop=loop, rms=rms_db(seg), peak=float(np.abs(x).max()), sr=sr)


def main():
    files = sorted(glob.glob(SRC + '/*.wav'))
    pk = SojuPack('B3 Organ', '#FF6B5B', 'Hammond B3 played by Barbara Dennerlein · Best Service (archive.org/details/best-service-barbara-dennerlein-b-3)', motif='drawbars')
    report = []
    with ProcessPoolExecutor(2) as ex:
        for reg, (name, cat, sus) in REG.items():
            fs = [f for f in files if f' - {reg} - ' in os.path.basename(f) and note_of(os.path.basename(f)) is not None]
            res = list(ex.map(process, [(f, sus, 'Leslie' in reg) for f in fs]))
            res.sort(key=lambda r: r['root'])
            offs = [((r['detected'] - r['root']) * 100) for r in res if r['detected'] is not None and r['ap'] < 0.1]
            octs = [round(o / 1200) for o in offs]
            # keys are named by the 8' pitch (as on a real B3); only the pedal-style bass is mapped to what you hear
            shift = -12 if cat == 'Organ Bass' else 0
            med = float(np.median([r['rms'] for r in res]))
            peak = max(r['peak'] for r in res)
            gain = min(10 ** ((-20 - med) / 20), 0.5 / peak, 3.0)
            zs = []
            roots = [r['root'] + shift for r in res]
            for i, r in enumerate(res):
                rt = roots[i]
                lo = rt - ((12 if len(res) < 30 else 6) if i == 0 else (rt - roots[i - 1]) // 2)
                hi = rt + ((12 if len(res) < 30 else 6) if i == len(res) - 1 else (roots[i + 1] - rt) - (roots[i + 1] - rt) // 2 - 1)
                fine = None
                if r['detected'] is not None and r['ap'] < 0.1:
                    c = (r['detected'] - r['root']) * 100; fine = c - round(c / 1200) * 1200
                z = Zone(src=r['f'], root=rt, lo=max(0, lo), hi=min(127, hi), start=r['start'],
                         gain=10 ** (max(-3, min(3, (med - r['rms']) / 2)) / 20),
                         tune=(-fine / 100 if fine is not None and 8 <= abs(fine) <= 60 else 0.0))
                if r['loop']:
                    ls, le, sc, longl = r['loop']
                    z.loop = (ls, le); z.xfade = int(min((0.3 if longl else 0.12) * r['sr'], 0.4 * (le - ls), ls))
                zs.append(z)
            pk.add_patch(name, cat, zs, gain=gain, velocity=0.0,
                         defaults=dict(release=8 if sus else 35, space=22, motion=0))
            scores = [r['loop'][2] for r in res if r['loop']]; nlong = sum(1 for r in res if r['loop'] and r['loop'][3])
            report.append((name, len(res), nlong, shift, round(float(np.median(offs)) if offs else 0), (round(float(np.median(scores)), 3), round(float(np.max(scores)), 3)) if scores else None))
    print(pk.write(OUT))
    for r in report: print('  %-16s notes=%d long_loops=%d octave_shift=%+d median_cents=%+d loop_mismatch(median,worst)=%s' % r)


if __name__ == '__main__':
    main()
