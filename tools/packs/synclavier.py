"""Synclavier packs from the ILIO "Synclavier Sampler Library - Keys and Guitars" Akai S1000 CD
(archive.org item synclavier-keys-and-guitars-akai). Keymaps, velocity splits, tuning, pan and loops all come from
the original Akai programs; A/B/C program families are complementary velocity splits and are merged into one patch."""
import collections, os, re, struct, sys
import numpy as np
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from sojupack import SojuPack, Zone
from analysis import detect_pitch, rms_db
from akai import Image, dec

ISO = os.environ.get('SYN_ISO', '/root/orbit/src/synclavier/synclavier.iso')
LOG = os.environ.get('SYN_LOG', '/root/orbit/syn_extract.log')
OUT = os.environ.get('PACKS_OUT', '/root/orbit/soju-packs')
CREDIT = 'Synclavier samples · ILIO Synclavier Sampler Library, Keys and Guitars (archive.org/details/synclavier-keys-and-guitars-akai)'

KEYS = re.compile(r'CONCERT|RHODES|WURLITZER|HARPSI|^CLAV|E PNO|EPNO|ELECTRIC PNO|DIGITAL EP|GLASS RHDS|PIANO HARP|PIANOTEK|WAVE PIANO|PIPE ORGAN|ROCK ORGAN|MELO PRC ORG|SYNTH ORGAN|ORGN PLUCK|ORGAN STRING')
GUITAR = re.compile(r'GTR|GUITAR|STRING$|^12 STRING|BANJO|NYLON|STEEL|STRT|STRAT|C ST |D MUTE|DIST|CHAPMAN|CLN ')


def i16(b):
    return struct.unpack('<h', bytes(b))[0] / 256.0


def s8(x):
    return x - 256 if x > 127 else x


def category(name):
    n = name.upper()
    if GUITAR.search(n) and not KEYS.search(n):
        for cat, rx in [('Acoustic', r'NYLON|STEEL|AC GTR|12 STRING|BANJO'), ('Electric Clean', r'CLN|STRT|STRAT|C ST'),
                        ('Electric Muted', r'MUTE|D MUTE'), ('Distorted', r'DIST|PWR'), ('Other', r'.')]:
            if re.search(cat and rx, n): return cat
    rules = [('Pianos', r'CONCERT|PIANO HARP|PIANOTEK|WAVE PIANO'), ('Electric Pianos', r'RHODES|WURLITZER|E PNO|EPNO|ELECTRIC PNO|DIGITAL EP|GLASS RHDS'),
             ('Harpsichords', r'HARPSI'), ('Clavs', r'CLAV'), ('Organs', r'ORGAN|ORGN|ORG'),
             ('Basses', r'BASS|BSS'), ('Voices', r'AAH|AHH|CHOIR|BOIZ|VOCAL'), ('Sequences', r'SEQ|KITCHEN'),
             ('Bells', r'BELL|CHIME|CRYSTAL|GLASS|KOTO|MARIM|XYLO|WINE|DAGBAR'), ('Atmospheres', r'^AMB|WASH|NOISE|GHOST|SPARK|EVIL|SPECTRAL|MYST|SEA|TERM'),
             ('Pads', r'PAD|STRNG|STRING'), ('Leads', r'LEAD|BUZZ|SQUARE|PWM|FLUTE|FLT|ZAPP')]
    for cat, rx in rules:
        if re.search(rx, n):
            return cat
    return 'Synths'


def nice(name):
    n = re.sub(r'\s+', ' ', name).strip().title()
    for a, b in [('Pno', 'Piano'), ('Rhds', 'Rhodes'), ('Harpsi', 'Harpsichord'), ('Ob ', 'OB '), ('Fm ', 'FM '), ('Strng', 'Strings'),
                 ('Brs', 'Brass'), ('Bss', 'Bass'), ('Orgn', 'Organ'), ('Prc', 'Perc'), ('Xcelent Flts', 'Excellent Flutes'),
                 ('Concert G', 'Concert Grand'), ('Cpl', 'Coupled'), ('Lut', 'Lute'), ('Nas', 'Nasal'), ('Rez', 'Res'), ('Clv', 'Clav'),
                 ('Obdx', 'OBDX'), ('Undr', 'Under')]:
        n = n.replace(a, b)
    return n


class Disc:
    def __init__(self, iso=None, log=None, img=None):
        self.img = img if img is not None else Image(iso or ISO, log or LOG)
        self.cache = {}

    def volume_samples(self, part, vol):
        key = (part['name'], vol['name'])
        if key not in self.cache:
            d = {}
            for kind, name, st, sz in vol['items']:
                if kind == 's':
                    try:
                        s = self.img.sample(part['name'], st, sz)
                    except Exception:
                        continue
                    d[s['name']] = s
            self.cache[key] = d
        return self.cache[key]


def program_zones(disc, part, vol, prog):
    kind, pname, st, sz = prog
    hdr, kgs = disc.img.program(part['name'], st, sz)
    smp = disc.volume_samples(part, vol)
    zs = []
    for k in kgs:
        lo, hi = k[3], k[4]
        kgt = i16(k[5:7])
        slots = []
        for zi, o in enumerate((34, 58, 82, 106)):
            nm = dec(k[o:o + 12])
            if not nm or nm not in smp:
                continue
            cp = len(k) > 135 and k[132 + zi] == 1   # 'constant pitch': zone ignores the keyboard
            slots.append(dict(name=nm, vlo=k[o + 12], vhi=k[o + 13], tune=i16(k[o + 14:o + 16]), loud=s8(k[o + 16]), pan=s8(k[o + 18]), cp=cp))
        # S3000 stereo convention: 'NAME      -L' plays together with 'NAME      -R'
        for sl in list(slots):
            if sl['name'].endswith('-L'):
                rn = sl['name'][:-2] + '-R'
                if rn in smp and not any(o['name'] == rn for o in slots):
                    slots.append(dict(sl, name=rn, pan=50))
                    sl['pan'] = -50
        # merge hard-panned L/R pairs on the same velocity range into one stereo zone
        used = set()
        for i, a in enumerate(slots):
            if i in used: continue
            pair = None
            for j, b in enumerate(slots):
                if j != i and j not in used and (a['vlo'], a['vhi']) == (b['vlo'], b['vhi']) and a['pan'] <= -40 and b['pan'] >= 40 \
                        and smp[a['name']]['root'] == smp[b['name']]['root']:
                    pair = j; break
            used.add(i)
            if pair is not None:
                used.add(pair)
                zs.append(dict(lo=lo, hi=hi, kgt=kgt, slot=a, right=slots[pair]))
            else:
                zs.append(dict(lo=lo, hi=hi, kgt=kgt, slot=a, right=None))
    return zs


def fill_velocity(zones):
    """Close velocity gaps per key range so every velocity sounds."""
    by = collections.defaultdict(list)
    for z in zones:
        by[(z.lo, z.hi)].append(z)
    for lst in by.values():
        lst.sort(key=lambda z: z.vlo)
        lst[0].vlo = 0; lst[-1].vhi = 127
        for a, b in zip(lst, lst[1:]):
            if b.vlo > a.vhi + 1:
                mid = (a.vhi + b.vlo) // 2
                a.vhi, b.vlo = mid, mid + 1
    return zones


def build_patch(disc, part, vol, progs):
    raw = []
    for pg in progs:
        raw += program_zones(disc, part, vol, pg)
    smp = disc.volume_samples(part, vol)
    zones, seen = [], set()
    for r in raw:
        a = smp[r['slot']['name']]
        key = (r['lo'], r['hi'], r['slot']['vlo'], r['slot']['vhi'], r['slot']['name'])
        if key in seen: continue
        seen.add(key)
        L = a['pcm'].astype(np.float32) / 32768.0
        if r['right'] is not None:
            b = smp[r['right']['name']]
            R = b['pcm'].astype(np.float32) / 32768.0
            n = min(len(L), len(R)); data = np.stack([L[:n], R[:n]], axis=1); pan = 0.0
            src = f"{part['name']}/{vol['name']}/{a['name']}+{b['name']}"
        else:
            data = L[:, None]; pan = max(-1.0, min(1.0, r['slot']['pan'] / 50.0))
            src = f"{part['name']}/{vol['name']}/{a['name']}"
        if len(data) < 64: continue
        loop = None
        if a['loops'] and a['ptype'] in (0, 1):
            ls, le, _ = a['loops'][0]
            if 0 <= ls < le < len(data) and le - ls >= 32:
                loop = (int(ls), int(le))
        tune = r['kgt'] + r['slot']['tune'] + a['tune'][0] + a['tune'][1] / 100.0
        tune = tune if abs(tune) <= 2.0 else 0.0
        gain = 10 ** (max(-20, min(12, r['slot']['loud'] * 0.25)) / 20)
        zones.append(Zone(src=src, data=data, sr=a['sr'] or 44100, root=int(a['root']), lo=int(r['lo']), hi=int(min(127, r['hi'])),
                          vlo=int(r['slot']['vlo']), vhi=int(r['slot']['vhi']), tune=tune, gain=gain, loop=loop,
                          xfade=0))
        zones[-1].fixed = bool(r['slot'].get('cp'))
        if loop:  # a few ms of crossfade smooths any loop point that is not quite seamless
            zones[-1].xfade = int(min(0.008 * (a['sr'] or 44100), 0.1 * (loop[1] - loop[0]), loop[0]))
        zones[-1].pan = pan
    return fill_velocity(zones)


def patch_level(zones):
    """Patch gain from the loudest velocity layer around the middle of the keyboard."""
    top = [z for z in zones if z.vhi >= 120] or zones
    mid = sorted(top, key=lambda z: abs(z.root - 60))[:4]
    rms = [rms_db(z.data[int(0.05 * z.sr):int(1.0 * z.sr)]) + 20 * np.log10(z.gain) for z in mid if len(z.data) > z.sr * 0.2]
    peak = max(float(np.abs(z.data).max()) * z.gain for z in zones)
    med = float(np.median(rms)) if rms else -20
    return min(10 ** ((-20 - med) / 20), 0.45 / max(peak, 1e-3), 4.0)


def octave_vote(zones):
    """Measure every zone; if >=75% of the clear readings sit a whole octave off, return that shift in semitones."""
    votes = []
    for z in zones:
        mono = z.data.mean(axis=1)
        if len(mono) < int(0.3 * z.sr): continue
        m, ap = detect_pitch(mono, z.sr, z.root, start=0.12, dur=0.35)
        if m is None or ap > 0.1: continue
        votes.append(round((m - z.root + z.tune) / 12))
    if votes and (len(votes) >= 2 or len(zones) == 1):
        top = max(set(votes), key=votes.count)
        if top != 0 and votes.count(top) / len(votes) >= 0.75:
            return 12 * top
    return 0


def pitch_report(name, zones):
    bad = []
    for z in sorted(zones, key=lambda z: (z.root, -z.vhi))[::max(1, len(zones) // 6)]:
        mono = z.data.mean(axis=1)
        m, ap = detect_pitch(mono, z.sr, z.root, start=0.15, dur=0.4)
        if m is None or ap > 0.1: continue
        c = (m - z.root + z.tune) * 100
        f = c - round(c / 1200) * 1200
        if abs(f) > 25 or abs(round(c / 1200)) >= 1: bad.append((z.root, round(c)))
    return bad


def families(vol):
    """Group a volume's programs: 'NAME 1A'/'NAME 1B' -> 'NAME 1'. Variants that only re-use the same samples are dropped."""
    g = collections.OrderedDict()
    for it in vol['items']:
        if it[0] != 'p': continue
        base = re.sub(r'(?<=\d)[A-C]$', '', it[1].strip())
        g.setdefault(base, []).append(it)
    return g


def main(which):
    disc = Disc()
    packs = {'keys': SojuPack('Synclavier Keys', '#5CE1D6', CREDIT, motif='keys'),
             'synths': SojuPack('Synclavier Synths', '#B79CFF', CREDIT, motif='rings'),
             'guitars': SojuPack('Synclavier Guitars', '#FFD166', CREDIT, motif='waves')}
    report = []
    for part in disc.img.parts:
        for vol in part['volumes']:
            fams = families(vol)
            if not fams: continue
            kept_sets = []
            for base, progs in fams.items():
                up = base.upper()
                if re.search(r'NO VEL|DBL', up): continue
                is_gtr = bool(GUITAR.search(up)) and not re.search(r'BSS|BASS|VOCAL', up)
                target = 'keys' if KEYS.search(up) else 'guitars' if is_gtr else 'synths'
                if target == 'synths' and GUITAR.search(up): continue   # held back from the shipped synth pack for now
                if target != which: continue
                zones = build_patch(disc, part, vol, progs)
                if not zones: continue
                sset = {z.src for z in zones}
                if any(sset <= k for k in kept_sets): continue   # same samples as an earlier variant
                kept_sets.append(sset)
                shift = octave_vote(zones) if (target != 'guitars' or 'PWR' in up) else 0   # guitars: trust the disc, except power chords (root measured an octave low)
                for z in zones: z.root += shift          # map by ear: the key you press plays the pitch you hear
                name, cat = nice(base), category(base)
                names = [p.name for p in packs[which].patches]
                if name in names: name = f'{name} {len([n for n in names if n.startswith(name)]) + 1}'
                packs[which].add_patch(name, cat, zones, gain=patch_level(zones), velocity=0.85 if cat in ('Pianos', 'Electric Pianos', 'Clavs', 'Acoustic', 'Electric Clean', 'Electric Muted', 'Distorted') else 0.6)
                bad = pitch_report(name, zones)
                report.append((name, cat, len(zones), bad, shift))
    out = packs[which].write(OUT)
    print(out, len(packs[which].patches), 'patches')
    for r in report:
        print('  %-26s %-16s zones=%-3d shift=%+d %s' % (r[0], r[1], r[2], r[4], ('PITCH? ' + str(r[3])) if r[3] else ''))


if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else 'keys')
