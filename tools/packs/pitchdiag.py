"""Spectral pitch diagnosis for a built pack: per zone, where is the lowest strong partial relative to the expected f0?"""
import json, os, sys
import numpy as np, soundfile as sf


def lowest_partial(x, sr, f_exp):
    x = x[int(0.1 * sr): int(0.1 * sr) + 32768]
    if len(x) < 8192: return None
    n = len(x)
    sp = np.abs(np.fft.rfft(x * np.hanning(n), 4 * n))
    f = np.fft.rfftfreq(4 * n, 1 / sr)
    band = (f > 25) & (f < 5000)
    pk = sp[band].max()
    # candidate partial frequencies relative to expected: test f0/4, f0/2, f0, 2f0 regions
    out = {}
    for mult in (0.25, 0.5, 1.0, 2.0):
        fc = f_exp * mult
        if fc < 25: continue
        sel = (f > fc * 0.97) & (f < fc * 1.03)
        if sel.any():
            out[mult] = round(20 * np.log10(sp[sel].max() / pk + 1e-9), 1)
    return out


def main(pack, names=None):
    pj = json.load(open(os.path.join(pack, 'pack.json')))
    for p in pj['patches']:
        if names and p['name'] not in names: continue
        rows = []
        zs = sorted(p['zones'], key=lambda z: z['root'])
        for z in zs[:: max(1, len(zs) // 5)]:
            x, sr = sf.read(os.path.join(pack, z['file']), always_2d=True)
            x = x[z.get('start', 0):].mean(axis=1)
            f_exp = 440 * 2 ** ((z['root'] - z.get('tune', 0) - 69) / 12)
            r = lowest_partial(x, sr, f_exp)
            if r: rows.append((z['root'], r))
        print('%-22s' % p['name'], '  '.join(f"{root}:" + ','.join(f"{k}x{v}" for k, v in r.items()) for root, r in rows))


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2:] or None)
