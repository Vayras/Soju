"""Hand-curated soju packs from Akai S1000/S3000 CDs.

A pack spec names the programs to keep (by their Akai name), what to call them, their category and any default
knob settings. Kits gather one-shot programs/samples onto single keys, played without pitch change."""
import math, os, re, sys
import numpy as np
sys.path.insert(0, os.path.dirname(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
import synclavier as S
from akaifs import AkaiFS
from sojupack import SojuPack, Zone
from analysis import rms_db

OUT = os.environ.get('PACKS_OUT', '/root/orbit/soju-packs')


class Source:
    """One or more Akai discs. Program names are looked up across all of them (first disc wins on clashes;
    'name@N' picks disc N explicitly)."""
    def __init__(self, isos):
        if isinstance(isos, str): isos = [isos]
        self.discs = [S.Disc(img=AkaiFS(i)) for i in isos]
        self.disc = self.discs[0]
        self.index = {}
        for di, disc in enumerate(self.discs):
            for part in disc.img.parts:
                for vol in part['volumes']:
                    for it in vol['items']:
                        if it[0] == 'p':
                            key = ' '.join(it[1].split()).upper()
                            self.index.setdefault(key, (part, vol, it, di))
                            self.index.setdefault(f'{key}@{di}', (part, vol, it, di))

    def vol_programs(self, volname):
        key = ' '.join(volname.split()).upper()
        for disc in self.discs:
            for part in disc.img.parts:
                for vol in part['volumes']:
                    if ' '.join(vol['name'].split()).upper() == key:
                        return [it[1] for it in vol['items'] if it[0] == 'p']
        raise KeyError(volname)

    def lookup(self, name):
        hit = self.index.get(' '.join(name.split()).upper())
        if hit is None:
            raise KeyError(f'program {name!r} not on disc')
        return hit

    def zones(self, prog):
        names = [prog] if isinstance(prog, str) else list(prog)
        allz, seen = [], set()
        for n in names:
            part, vol, it, di = self.lookup(n)
            for z in S.build_patch(self.discs[di], part, vol, [it]):
                z.src = f'{di}:{z.src}'
                k = (z.src, z.lo, z.hi, z.vlo, z.vhi)
                if k not in seen:
                    seen.add(k); allz.append(z)
        return allz


def kit_zones(items, first=36, group_fn=None):
    """items: list of (src, data(frames,ch), sr). One sample per key from `first` upward, root = key (no repitch)."""
    zs = []
    for i, (src, data, sr) in enumerate(items):
        k = first + i
        zs.append(Zone(src=src, data=data, sr=sr, root=k, lo=k, hi=k, group=group_fn(i, src) if group_fn else 0))
    return zs


def level(zones, target=-20.0, peak=0.45, oneshot=False):
    if oneshot:
        rms = [rms_db(z.data[: int(0.4 * z.sr)]) + 20 * np.log10(z.gain) for z in zones]
        med = float(np.median(rms)) if rms else -20
        pk = max(float(np.abs(z.data).max()) * z.gain for z in zones)
        return min(10 ** ((target + 2 - med) / 20), peak / max(pk, 1e-3), 4.0)
    return S.patch_level(zones)


def build(spec):
    """spec: dict(iso, name, accent, credit, motif, patches=[dict(prog|zones, name, cat, defaults, shift, velocity, oneshot)])"""
    src = Source(spec.get('isos') or spec['iso'])
    pk = SojuPack(spec['name'], spec['accent'], spec['credit'], motif=spec.get('motif', 'rings'))
    report = []
    for p in spec['patches']:
        if 'zones' in p:
            zones = p['zones'](src) if callable(p['zones']) else p['zones']
        else:
            zones = src.zones(p['prog'])
        if not zones:
            print('  (empty)', p['name']); continue
        if p.get('srfix', spec.get('srfix')) and not p.get('oneshot'):
            srfix(zones)
        if p.get('offset_fix'):
            offset_fix(zones)
        if p.get('retune', spec.get('retune')) and not p.get('oneshot') and not p.get('fixed'):
            retune(zones, hi=p.get('retune_hi', 260))
        if 'root' in p:   # curator's ear/spectrum decision for single-sample patches
            for z in zones: z.root, z.tune = p['root'], p.get('tune', 0.0)
            p = dict(p, autoroot=True)
        elif p.get('autoroot'):
            autoroot(zones)
        if all(z.fixed for z in zones): p = dict(p, fixed=p.get('fixed', 'disc'))
        relmoved = relative_octaves(zones) if (p.get('relfix') and not p.get('oneshot')) else 0
        shift = p.get('shift', 'auto')
        if shift == 'auto':
            shift = 0 if (p.get('oneshot') or p.get('fixed') or p.get('autoroot')) else S.octave_vote(zones)
        for z in zones: z.root += shift
        one = p.get('oneshot', False)
        if p.get('fixed') == 'keep':
            for z in zones: z.fixed = True
        if p.get('fixed') is True:
            for z in zones: z.fixed = True
            lo_min = min(z.lo for z in zones); hi_max = max(z.hi for z in zones)
            for z in zones:
                if z.lo == lo_min: z.lo = 0
                if z.hi == hi_max: z.hi = 127
        moved = 0
        if not one and not p.get('fixed') and not p.get('autoroot') and p.get('octfix', True):
            extra, moved = octave_fix(zones, p['name'])
            shift += extra
        gain = level(zones, oneshot=one) * p.get('trim', 1.0)
        pk.add_patch(p['name'], p['cat'], zones, gain=gain, velocity=p.get('velocity'), defaults=p.get('defaults'),
                     edge=0 if (one or p.get('fixed')) else p.get('edge', 18), oneshot=one)
        bad = [] if (one or p.get('fixed')) else S.pitch_report(p['name'], zones)
        report.append((p['name'], p['cat'], len(zones), shift, (['moved %d zones' % (moved + relmoved)] if (moved + relmoved) else []) + bad))
    out = pk.write(OUT)
    print(out, len(pk.patches), 'patches')
    for r in report:
        print('  %-24s %-14s zones=%-3d shift=%+d %s' % (r[0], r[1], r[2], r[3], ('PITCH? ' + str(r[4])) if r[4] else ''))
    return out


def D(tone=100, a=None, r=None, motion=None, echo=None, space=None):
    from sojupack import knob_for, ATTACK, RELEASE
    d = dict(tone=tone)
    if a is not None: d['attack'] = knob_for(ATTACK, max(a, 0.001))
    if r is not None: d['release'] = knob_for(RELEASE, r)
    for k, v in (('motion', motion), ('echo', echo), ('space', space)):
        if v is not None: d[k] = v
    return d


def kit_from_programs(progs, first=36):
    """One-shot kit: the first zone of each single-sample program, one per key."""
    def f(src):
        items = []
        for pname in progs:
            z = src.zones(pname)[0]
            items.append((z.src, z.data, z.sr))
        return kit_zones(items, first)
    return f


def _partials(z):
    x = z.data.mean(axis=1)
    x = x[int(0.1 * z.sr): int(0.1 * z.sr) + 32768]
    if len(x) < 8192: return None
    n = len(x)
    sp = np.abs(np.fft.rfft(x * np.hanning(n), 4 * n))
    f = np.fft.rfftfreq(4 * n, 1 / z.sr)
    pk = sp[(f > 25) & (f < 5000)].max()
    f0 = 440 * 2 ** ((z.root - z.tune - 69) / 12)
    out = {}
    for m in (0.5, 1.0, 2.0):
        sel = (f > f0 * m * 0.97) & (f < f0 * m * 1.03) & (f > 25)
        out[m] = 20 * np.log10(sp[sel].max() / pk + 1e-9) if sel.any() else -99
    return out


def octave_fix(zones, name=''):
    """Spectral octave check. A zone is 'low' when its strongest low partial sits an octave under the root.
    Majority low -> shift the whole patch down. A single zone is only moved when it is clearly an octave down
    while its neighbours in the same velocity layer clearly are not (so sub-oscillator patches are left alone)."""
    info = []
    for z in zones:
        p = _partials(z)
        if p is None or max(p[0.5], p[1.0]) < -6:
            info.append(None); continue
        low = p[0.5] >= -2.5 and p[1.0] <= -6
        if not low and p[0.5] >= -9:   # second opinion from YIN
            mono = z.data.mean(axis=1)
            m, ap = S.detect_pitch(mono, z.sr, z.root, start=0.12, dur=0.35) if len(mono) > 0.5 * z.sr else (None, 1)
            if m is not None and ap < 0.1 and round((m - z.root + z.tune) / 12) == -1:
                low = True
        info.append((low, p))
    clear = [i for i in info if i]
    if clear and sum(1 for i in clear if i[0]) / len(clear) >= 0.6:
        for z in zones: z.root -= 12
        return -12, 0
    moved = 0
    layers = {}
    for idx, z in enumerate(zones):
        layers.setdefault((z.vlo, z.vhi), []).append(idx)
    for idxs in layers.values():
        idxs.sort(key=lambda i: zones[i].root)
        for k, i in enumerate(idxs):
            if not info[i] or not info[i][0]: continue
            p = info[i][1]
            if not (p[0.5] >= -2.5 and p[1.0] <= -8): continue
            nb = [idxs[j] for j in (k - 1, k + 1) if 0 <= j < len(idxs)]
            if nb and all(info[n] and info[n][1][0.5] < -20 for n in nb):
                zones[i].root -= 12; moved += 1
    return 0, moved


def _level_at(sp, f, fc):
    sel = (f > fc * 0.97) & (f < fc * 1.03)
    return sp[sel].max() if sel.any() else 0.0


def _octave_settle(x, sr, m):
    """Move a YIN reading to the octave the spectrum supports: up while the claimed fundamental is
    nearly absent but its octave is strong, down while a strong partial sits an octave below."""
    seg = x[int(0.05 * sr): int(0.05 * sr) + 65536]
    if len(seg) < 4096: return m
    n = len(seg)
    sp = np.abs(np.fft.rfft(seg * np.hanning(n), 4 * n)); f = np.fft.rfftfreq(4 * n, 1 / sr)
    pk = sp[(f > 20) & (f < 6000)].max() + 1e-12
    db = lambda midi: 20 * np.log10(_level_at(sp, f, 440 * 2 ** ((midi - 69) / 12)) / pk + 1e-12)
    for _ in range(3):
        if db(m) < -24 and db(m + 12) > -10: m += 12
        else: break
    for _ in range(2):
        if m - 12 > 12 and db(m - 12) > -6 and db(m) < db(m - 12) + 3: m -= 12
        else: break
    return m


def autoroot(zones, max_sd=25):
    """Set each zone's root/tune from its measured pitch (for discs whose sample roots were left at 60)."""
    from analysis import free_pitch
    n = 0
    for z in zones:
        if z.fixed: continue
        mono = z.data.mean(axis=1)
        m, sd, nf = free_pitch(mono, z.sr)
        if m is None or sd > max_sd: continue
        m = _octave_settle(mono, z.sr, m)
        span = (z.lo, z.hi)
        r = int(round(m))
        z.root, z.tune = r, round(r - m, 3)
        n += 1
    return n


def bank(progs, first=36, kinds=None, limit=None, group=0, loops=True, per=None):
    """Fixed-pitch bank: every distinct sample of the given programs, one per key from `first`."""
    def f(src):
        items, seen = [], set()
        for pn in progs:
            took = 0
            for z in sorted(src.zones(pn), key=lambda z: (z.lo, z.vlo)):
                if z.src in seen: continue
                if per and took >= per: break
                if kinds and not re.search(kinds, z.src.split('/')[-1]): continue
                seen.add(z.src); items.append(z); took += 1
        if limit: items = items[:limit]
        out = []
        for i, z in enumerate(items):
            k = first + i
            z.lo = z.hi = k; z.root = k; z.fixed = True; z.vlo, z.vhi = 0, 127; z.group = group
            if not loops: z.loop = None
            out.append(z)
        return out
    return f


def _logspec(z, lo=30.0, hi=8000.0, bpo=48):
    x = z.data.mean(axis=1)
    a = int(0.08 * z.sr); seg = x[a:a + 32768]
    if len(seg) < 4096: seg = x[:32768]
    if len(seg) < 2048: return None
    n = len(seg)
    sp = np.abs(np.fft.rfft(seg * np.hanning(n), 2 * n)); f = np.fft.rfftfreq(2 * n, 1 / z.sr)
    edges = lo * 2 ** (np.arange(int(np.log2(hi / lo) * bpo) + 1) / bpo)
    idx = np.searchsorted(f, edges)
    out = np.array([sp[i:j].max() if j > i else 0 for i, j in zip(idx[:-1], idx[1:])])
    out = np.log(out + out.max() * 1e-4)
    out -= out.mean()
    return out / (np.linalg.norm(out) + 1e-9)


def relative_octaves(zones, report=False, margin=0.1):
    """Within each velocity layer, compare neighbouring zones' spectra at the labelled pitch distance and at one
    octave either side. Octave slips are accumulated along the keyboard; the majority keeps its labels and the
    odd zones are re-labelled to match."""
    bpo = 48
    layers = {}
    for z in zones:
        if not z.fixed: layers.setdefault((z.vlo, z.vhi, z.data.shape[1]), []).append(z)
    fixes = 0
    for lz in layers.values():
        lz.sort(key=lambda z: z.root - z.tune)
        specs = [_logspec(z) for z in lz]
        c = [0]
        for k in range(1, len(lz)):
            a, b = specs[k - 1], specs[k]
            d = 0
            if a is not None and b is not None:
                exp = (lz[k].root - lz[k].tune) - (lz[k - 1].root - lz[k - 1].tune)
                scores = {}
                for o in (-12, 0, 12):
                    sh = int(round((exp + o) * bpo / 12))
                    if abs(sh) >= len(a) - 8: continue
                    aa = a[:len(a) - sh] if sh >= 0 else a[-sh:]
                    bb = b[sh:] if sh >= 0 else b[:len(b) + sh]
                    scores[o] = float((aa * bb).sum())
                if scores:
                    best = max(scores, key=scores.get)
                    if best != 0 and scores[best] > scores.get(0, -1) + margin:
                        d = best
                    if report: print('   ', lz[k - 1].root, '->', lz[k].root, {o: round(v, 2) for o, v in scores.items()}, d)
            c.append(c[-1] + d)
        mode = max(set(c), key=c.count)
        for z, ck in zip(lz, c):
            if ck != mode:
                z.root += ck - mode; fixes += 1
    return fixes


def srfix(zones, real=48000.0):
    """Some discs mix 48 kHz recordings into headers that say 44.1 kHz: those zones measure ~147 cents flat.
    Fix them one by one (pitch measured against the zone's own root and tune)."""
    from analysis import free_pitch
    shift = 1200 * math.log2(real / 44100.0)
    n = 0; hit = miss = 0; unsure = []
    for z in zones:
        if z.fixed or abs(z.sr - 44100) > 1: continue
        m, sd, nf = free_pitch(z.data.mean(axis=1), z.sr)
        if m is None or sd > 25: unsure.append(z); continue
        off = (m - z.root + z.tune) * 100
        off -= round(off / 1200) * 1200
        if abs(off + shift) < 35:
            z.sr = int(real); n += 1; hit += 1
        elif abs(off) < 35:
            miss += 1
        else:
            unsure.append(z)
    if hit >= 3 and hit >= 3 * miss:      # the patch is a 48k recording: fix the zones we couldn't measure too
        for z in unsure: z.sr = int(real); n += 1
    return n


def retune(zones, lo=20, hi=260):
    """Tune each pitched zone by measurement when it is clearly off (lo..hi cents, ignoring octaves)."""
    from analysis import free_pitch
    n = 0
    for z in zones:
        if z.fixed: continue
        m, sd, nf = free_pitch(z.data.mean(axis=1), z.sr)
        if m is None or sd > 20 or nf < 3: continue
        off = (m - z.root + z.tune) * 100 * (44100.0 / 44100.0)
        off -= round(off / 1200) * 1200
        if lo <= abs(off) <= hi:
            z.tune -= off / 100.0; n += 1
    return n


def groove_bands(kits, bands, first=36, name_keys=False):
    """Several groove kits in one patch per tempo band: kit after kit up the keyboard, each loop tagged with its kit's tempo.
    bands: [(lo, hi)] inclusive BPM. Returns [(label, zones_fn)]."""
    out = []
    for lo, hi in bands:
        ks = [k for k in kits if lo <= k[0] <= hi]
        if not ks: continue
        def f(src, ks=ks):
            zs, seen = [], set()
            for bpm, name, order in ks:
                for z in bank(order, first=0)(src):
                    if z.src in seen: continue
                    seen.add(z.src); z.tempo = bpm; zs.append(z)
            zs = zs[:128 - first]
            for i, z in enumerate(zs):
                z.lo = z.hi = z.root = first + i
            return zs
        out.append((f'{lo}-{hi}' if lo != hi else f'{lo}', f, ks))
    return out


def auto_bands(kits, per=56):
    """Split tempo-sorted kits into bands of about `per` loops (estimated from each kit's program count)."""
    bands, cur, n = [], [], 0
    for k in kits:
        c = len(k[2])
        if cur and n + c > per and cur[-1][0] != k[0]:
            bands.append((cur[0][0], cur[-1][0])); cur, n = [], 0
        cur.append(k); n += c
    if cur: bands.append((cur[0][0], cur[-1][0]))
    return bands


def groove_kits(src, fix=None, skip=None):
    """Spectrasonics groove discs: one volume per kit, named '<bpm> <NAME>'. Returns [(bpm, name, [programs])] with the
    single-loop programs first and the key-mapped kit programs after (their extra loops land on the following keys)."""
    out, seen = [], set()
    fix = fix or {}
    for di, disc in enumerate(src.discs):
        for part in disc.img.parts:
            for vol in part['volumes']:
                m = re.match(r'\s*(\d{2,3})[\s-]+(.+?)\s*$', vol['name'])
                if not m: continue
                bpm, raw = int(m.group(1)), ' '.join(m.group(2).split())
                if (bpm, raw) in seen or (skip and re.search(skip, raw)): continue
                seen.add((bpm, raw))
                progs = [it[1] for it in vol['items'] if it[0] == 'p']
                if not progs: continue
                multi = [p for p in progs if re.search(r'ELEMENTS|REMIXES|FILLS|MENU', p)]
                singles = [p for p in progs[1:] if p not in multi]
                order = [f'{p}@{di}' for p in singles + [progs[0]] + multi]
                out.append((bpm, fix.get(raw, raw.title()), order))
    return sorted(out)


def offset_fix(zones, cents=1200 * math.log2(48000 / 44100.0)):
    """Whole-patch version of srfix for instruments with their own tuning (gamelan): when most zones sound one
    48k/44.1k step (about 147 cents) off, move every zone by exactly that step, keeping the tuning between notes."""
    from analysis import free_pitch
    offs = []
    for z in zones:
        m, sd, nf = free_pitch(z.data.mean(axis=1), z.sr)
        if m is None or sd > 25: continue
        o = (m - z.root + z.tune) * 100
        offs.append(o - round(o / 1200) * 1200)
    if len(offs) < 2: return 0
    for sign in (1, -1):
        near = sum(1 for o in offs if abs(o - sign * cents) < 40)
        if near >= 0.6 * len(offs):
            for z in zones: z.tune -= sign * cents / 100.0
            return sign
    return 0
