"""Cut long recordings (CD audio tracks, 'multisample' WAVs that play note after note) into soju zones.

    regions(x, sr)            -> [(start, end)] sound islands separated by silence
    multisample(path)         -> pitched zones, one per detected note, mapped across the keyboard
    hits(path)                -> one-shot zones, one per hit (for kits)
    onsets(x, sr)             -> slice points for chopping a break"""
import os, sys
import numpy as np, soundfile as sf
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from sojupack import Zone
from analysis import free_pitch, find_loop


def env_db(x, sr, hop_s=0.005):
    m = x.mean(axis=1) if x.ndim > 1 else x
    hop = max(1, int(hop_s * sr))
    n = len(m) // hop
    e = np.sqrt((m[: n * hop].reshape(n, hop) ** 2).mean(axis=1) + 1e-12)
    return 20 * np.log10(e), hop


def regions(x, sr, floor_db=-50, rel_db=-48, min_gap=0.12, min_len=0.04, pre=0.004):
    """Islands of sound: above max(floor, peak+rel) dB, merged across gaps shorter than min_gap."""
    e, hop = env_db(x, sr)
    thr = max(floor_db, e.max() + rel_db)
    on = e > thr
    out, i, n = [], 0, len(on)
    while i < n:
        if not on[i]: i += 1; continue
        j = i
        while j < n:
            if on[j]: j += 1; continue
            k = j
            while k < n and not on[k]: k += 1
            if (k - j) * hop / sr < min_gap and k < n: j = k; continue
            break
        a, b = i * hop, min(len(x), j * hop)
        if (b - a) / sr >= min_len:
            out.append((max(0, a - int(pre * sr)), b))
        i = j
    return out


def _tail_fade(y, sr, ms=8):
    n = min(len(y) // 4, int(sr * ms / 1000))
    if n > 1: y[-n:] *= np.linspace(1, 0, n)[:, None]
    return y


def load(path):
    x, sr = sf.read(path, always_2d=True, dtype='float32')
    if x.shape[1] > 2: x = x[:, :2]
    return x, sr


def multisample(path, loop=True, min_note=0.15, src_tag=None, regions_kw=None, groups=False):
    """Pitched zones, one per detected note; key ranges split halfway between neighbouring roots.
    A recording that plays several sounds one after another (each walking up the keyboard) is split into
    groups wherever the pitch falls back; groups=True returns them all, else the first."""
    x, sr = load(path)
    found = []
    for a, b in regions(x, sr, **(regions_kw or {})):
        y = x[a:b]
        if len(y) < min_note * sr: continue
        m, sd, nf = free_pitch(y.mean(axis=1), sr)
        if m is None or sd > 30: continue
        found.append((m, a, b, float(np.sqrt((y ** 2).mean()))))
    runs, cur = [], []
    for f in found:
        if cur and f[0] < cur[-1][0] - 1.5:
            runs.append(cur); cur = []
        cur.append(f)
    if cur: runs.append(cur)
    out = [_zones_from(run, x, sr, loop, src_tag or path) for run in runs if len(run) >= 2]
    if groups: return out
    return out[0] if out else []


def _zones_from(found, x, sr, loop, tag):
    best = {}
    for m, a, b, r in found:
        k = int(round(m))
        if k not in best or r > best[k][3]: best[k] = (m, a, b, r)
    keys = sorted(best)
    zones = []
    for i, k in enumerate(keys):
        m, a, b, r = best[k]
        y = _tail_fade(x[a:b].copy(), sr)
        lo = 0 if i == 0 else (keys[i - 1] + k) // 2 + 1
        hi = 127 if i == len(keys) - 1 else (k + keys[i + 1]) // 2
        z = Zone(src=f'{tag}#{a}', data=y, sr=sr, root=k, lo=lo, hi=hi, tune=round(k - m, 3))
        if loop and len(y) > 0.6 * sr:
            f0 = 440 * 2 ** ((m - 69) / 12)
            try:
                lp = find_loop(y, sr, f0, int(0.25 * len(y)), int(0.9 * len(y)), min_len_s=0.2, xfade_s=0.02)
            except Exception:
                lp = None
            if lp and lp[3] < 0.2:
                z.loop = (int(lp[0]), int(lp[1])); z.xfade = int(min(lp[2], 0.2 * (lp[1] - lp[0]), lp[0]))
        zones.append(z)
    return zones


def hits(path, first=36, limit=None, src_tag=None, regions_kw=None, max_len=4.0):
    x, sr = load(path)
    zs = []
    for a, b in regions(x, sr, **(regions_kw or {})):
        b = min(b, a + int(max_len * sr))
        y = _tail_fade(x[a:b].copy(), sr)
        k = first + len(zs)
        zs.append(Zone(src=f'{src_tag or path}#{a}', data=y, sr=sr, root=k, lo=k, hi=k, fixed=True))
        if limit and len(zs) >= limit: break
    return zs


def onsets(x, sr, min_gap=0.06, sens=1.6):
    """Spectral-flux onsets -> frame indices (sample positions)."""
    m = x.mean(axis=1) if x.ndim > 1 else x
    n, hop = 1024, 256
    if len(m) < n * 2: return [0]
    frames = np.lib.stride_tricks.sliding_window_view(m, n)[::hop] * np.hanning(n)
    S = np.abs(np.fft.rfft(frames, axis=1))
    flux = np.maximum(0, np.diff(np.log1p(S * 10), axis=0)).sum(axis=1)
    flux = np.concatenate([[0], flux])
    w = 16
    med = np.array([np.median(flux[max(0, i - w): i + w]) for i in range(len(flux))])
    pk = []
    last = -1e9
    for i in range(1, len(flux) - 1):
        if flux[i] > sens * med[i] + 1e-3 and flux[i] >= flux[i - 1] and flux[i] >= flux[i + 1]:
            t = i * hop
            if t - last >= min_gap * sr:
                pk.append(t); last = t
    # nudge each onset back to the nearest preceding quiet point (zero crossing within 3 ms)
    out = []
    for t in pk:
        lo = max(0, t - int(0.003 * sr))
        seg = np.abs(m[lo:t + 1])
        out.append(lo + int(np.argmin(seg)) if len(seg) else t)
    return sorted(set([0] + out))


def tempo(x, sr, lo=70, hi=190):
    """Rough tempo from the onset-strength autocorrelation."""
    m = x.mean(axis=1) if x.ndim > 1 else x
    hop = 512
    e = np.sqrt(np.convolve(m ** 2, np.ones(hop) / hop, 'same')[::hop] + 1e-12)
    d = np.maximum(0, np.diff(np.log(e)))
    d -= d.mean()
    ac = np.correlate(d, d, 'full')[len(d) - 1:]
    lags = np.arange(len(ac)) * hop / sr
    best, bv = None, -1e9
    for bpm in np.arange(lo, hi, 0.5):
        L = 60 / bpm
        idx = [int(round(k * L * sr / hop)) for k in (1, 2, 4)]
        if idx[-1] >= len(ac): continue
        v = sum(ac[i] for i in idx)
        if v > bv: bv, best = v, bpm
    return best
