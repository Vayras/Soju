"""Shared sample analysis for soju pack building: pitch (YIN), loops, levels, zones."""
import math, os, re, struct
import numpy as np
import soundfile as sf

NOTE = {'C': 0, 'C#': 1, 'DB': 1, 'D': 2, 'D#': 3, 'EB': 3, 'E': 4, 'F': 5, 'F#': 6, 'GB': 6,
        'G': 7, 'G#': 8, 'AB': 8, 'A': 9, 'A#': 10, 'BB': 10, 'B': 11}


def name_to_midi(s, c1=36):
    """'C#3' -> midi, with C1 == c1 (these CDs use C1=36, i.e. C3=60)."""
    m = re.match(r'^([A-Ga-g])([#b]?)(-?\d)$', s.strip())
    if not m:
        return None
    k = m.group(1).upper() + {'#': '#', 'b': 'B', '': ''}[m.group(2)]
    return c1 + (int(m.group(3)) - 1) * 12 + NOTE[k]


def read_smpl(path):
    d = open(path, 'rb').read()
    i = d.find(b'smpl')
    if i < 0:
        return None, []
    unity = struct.unpack('<I', d[i + 20:i + 24])[0]
    n = struct.unpack('<I', d[i + 36:i + 40])[0]
    loops = []
    for k in range(n):
        o = i + 44 + 24 * k
        _, typ, st, en, frac, cnt = struct.unpack('<IIIIII', d[o:o + 24])
        loops.append((st, en))
    return unity, loops


def yin(x, sr, fmin=27.0, fmax=4200.0, thr=0.12):
    """Return (f0, confidence-ish aperiodicity) for a mono segment, or (None, 1)."""
    x = x.astype(np.float64)
    x = x - x.mean()
    if len(x) < 2048 or np.max(np.abs(x)) < 1e-4:
        return None, 1.0
    tmax = min(int(sr / fmin), len(x) // 2 - 1)
    tmin = max(2, int(sr / fmax))
    W = len(x) - tmax
    # difference function via FFT autocorrelation
    n = 1 << int(math.ceil(math.log2(len(x) * 2)))
    X = np.fft.rfft(x, n)
    acf = np.fft.irfft(X * np.conj(X), n)[:tmax + 1]
    c = np.concatenate([[0.0], np.cumsum(x * x)])
    e0 = c[W] - c[0]
    et = c[np.arange(tmax + 1) + W] - c[np.arange(tmax + 1)]
    # restrict acf to window W (approximation good for stationary segments)
    d = e0 + et - 2 * acf * (W / len(x))
    d[0] = 0
    cm = np.ones_like(d)
    cs = np.cumsum(d[1:])
    cm[1:] = d[1:] * np.arange(1, tmax + 1) / np.maximum(cs, 1e-12)
    idx = np.where(cm[tmin:] < thr)[0]
    if len(idx) == 0:
        t = int(np.argmin(cm[tmin:]) + tmin)
        if cm[t] > 0.35:
            return None, float(cm[t])
    else:
        t = int(idx[0] + tmin)
        while t + 1 <= tmax and cm[t + 1] < cm[t]:
            t += 1
    tt = float(t)
    if 0 < t < tmax:
        a, b, cc = cm[t - 1], cm[t], cm[t + 1]
        den = a - 2 * b + cc
        if den != 0:
            tt = t + 0.5 * (a - cc) / den
    return sr / tt, float(cm[t])


def midi_of(f):
    return 69 + 12 * math.log2(f / 440.0)


def detect_pitch(mono, sr, expect_midi=None, start=0.15, dur=0.6):
    a = int(start * sr)
    seg = mono[a:a + int(dur * sr)]
    if len(seg) < 4096:
        seg = mono[:int(dur * sr)]
    fmin = 27.0
    fmax = 4200.0
    if expect_midi is not None:
        fe = 440 * 2 ** ((expect_midi - 69) / 12)
        fmin, fmax = fe / 2.6, min(fe * 2.6, sr / 4)
    f, ap = yin(seg, sr, fmin=fmin, fmax=fmax)
    return (midi_of(f) if f else None), ap


def lead_silence(x, sr, db=-48):
    m = np.abs(x).max(axis=1) if x.ndim > 1 else np.abs(x)
    nz = np.nonzero(m > 10 ** (db / 20))[0]
    return int(nz[0]) if len(nz) else 0


def rms_db(x):
    return 20 * math.log10(max(1e-9, float(np.sqrt(np.mean(np.square(x))))))


def find_loop(x, sr, f0, a, b, min_len_s=0.35, xfade_s=0.05):
    """Search a loop inside [a,b) frames on a stereo/mono float array.
    Loop length is a whole number of periods; ends are chosen to minimise waveform mismatch.
    Returns (start, end, crossfade_frames, score)."""
    mono = x.mean(axis=1) if x.ndim > 1 else x
    per = sr / f0
    xf = int(xfade_s * sr)
    best = None
    win = max(64, int(per * 2))
    L0 = max(min_len_s * sr, per * 4)
    starts = np.linspace(a + xf + win, a + (b - a) * 0.45, 12).astype(int)
    for s in starts:
        for k in range(int(L0 / per), int((b - s - win - 4) / per) + 1, max(1, int(0.05 * sr / per))):
            e = int(round(s + k * per))
            if e + win >= b or e - s < L0:
                continue
            # refine end within +-2 frames
            for de in (-2, -1, 0, 1, 2):
                ee = e + de
                d = mono[s - win:s + win] - mono[ee - win:ee + win]
                sc = float(np.sqrt(np.mean(d * d))) / (float(np.sqrt(np.mean(mono[s - win:s + win] ** 2))) + 1e-9)
                if best is None or sc < best[3]:
                    best = (int(s), int(ee), xf, sc)
    return best


def zones(roots, lo_limit=0, hi_limit=127):
    """Split the keyboard between sorted root notes."""
    roots = sorted(roots)
    out = []
    for i, r in enumerate(roots):
        lo = lo_limit if i == 0 else (roots[i - 1] + r) // 2 + 1
        hi = hi_limit if i == len(roots) - 1 else (r + roots[i + 1]) // 2
        out.append((r, lo, hi))
    return out


def check_pitch(x, sr, root, start_frame, dur=0.5):
    """Fine tuning offset in cents of a sample against its root (octave folded), or None if unclear."""
    mono = x.mean(axis=1) if x.ndim > 1 else x
    m, ap = detect_pitch(mono, sr, root, start=start_frame / sr, dur=dur)
    if m is None or ap > 0.1:
        return None
    c = (m - root) * 100
    return c - round(c / 1200) * 1200


def free_pitch(mono, sr, fmin=25.0, fmax=1500.0):
    """Pitch with no prior: YIN over several frames of the body. -> (midi float, spread in cents, n_frames) or (None, None, 0)"""
    n = len(mono)
    fl = int(min(0.3 * sr, max(0.08 * sr, n / 3)))
    starts = np.linspace(int(0.04 * sr), max(int(0.04 * sr), n - fl), num=8).astype(int)
    ms = []
    for a in starts:
        seg = mono[a:a + fl]
        if len(seg) < fl: continue
        f, ap = yin(seg, sr, fmin=fmin, fmax=fmax, thr=0.15)
        if f and f > 0 and ap < 0.25:
            ms.append(midi_of(f))
    if len(ms) < 2:
        return None, None, len(ms)
    ms = np.array(ms)
    med = float(np.median(ms))
    good = ms[np.abs(ms - med) < 0.5]
    if len(good) < max(2, len(ms) // 2):
        return None, None, len(ms)
    return float(good.mean()), float(good.std() * 100), len(good)
