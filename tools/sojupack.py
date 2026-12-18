"""Write a soju pack: <out>/<Pack>/pack.json + samples/*.flac + skin/bg.png

Usage from a pack script:
    pk = SojuPack('Matrix 12', accent='#FFB35C', credit='...')
    pk.add_patch(name, category, zones=[Zone(...)], gain=0.8, velocity=0.6, defaults={...})
    pk.write('/path/to/Packs')
"""
import json, math, os, re, shutil
from dataclasses import dataclass, field
import numpy as np
import soundfile as sf

# soju knob curves (must match Source/Pack.cpp)
def _interp_log(t, x):
    if x <= t[0][0]: return t[0][1]
    for (x0, y0), (x1, y1) in zip(t, t[1:]):
        if x <= x1:
            a = (x - x0) / (x1 - x0)
            return math.exp(math.log(y0) + a * (math.log(y1) - math.log(y0)))
    return t[-1][1]

ATTACK = [(0, 0.001), (10, 0.006), (25, 0.03), (40, 0.1), (55, 0.3), (70, 0.75), (85, 1.8), (100, 4.0)]
RELEASE = [(0, 0.04), (15, 0.1), (30, 0.25), (45, 0.55), (60, 1.1), (75, 2.2), (90, 4.5), (100, 8.0)]

def knob_for(table, seconds):
    return min(range(101), key=lambda k: abs(math.log(_interp_log(table, k)) - math.log(max(seconds, 1e-4))))

# category feel: attack s, release s, motion, echo, space, velocity
STYLE = {
    'Pads': (0.0, 1.8, 22, 0, 34, 0.45), 'Strings': (0.0, 1.1, 16, 0, 30, 0.55), 'Voices': (0.0, 1.5, 22, 0, 34, 0.45),
    'Brass': (0.0, 0.35, 10, 0, 22, 0.7), 'Leads': (0.0, 0.25, 0, 14, 20, 0.7), 'Synths': (0.0, 0.45, 12, 0, 24, 0.7),
    'Basses': (0.0, 0.12, 0, 0, 6, 0.75), 'Organs': (0.0, 0.08, 0, 0, 22, 0.0), 'Keys': (0.0, 0.45, 0, 0, 22, 0.85),
    'Pianos': (0.0, 0.35, 0, 0, 20, 0.9), 'Electric Pianos': (0.0, 0.4, 10, 0, 22, 0.85), 'Plucked': (0.0, 0.4, 0, 0, 22, 0.85),
    'Mallets': (0.0, 0.6, 0, 0, 24, 0.85), 'Bells': (0.0, 1.2, 8, 0, 30, 0.8), 'Textures': (0.0, 2.0, 20, 10, 40, 0.4),
    'Atmospheres': (0.0, 2.5, 18, 12, 44, 0.4), 'Drones': (0.4, 3.0, 22, 8, 46, 0.3), 'FX': (0.0, 1.0, 0, 18, 30, 0.6),
    'Kits': (0.0, 0.3, 0, 0, 12, 0.8), 'Breaks': (0.0, 0.3, 0, 0, 10, 0.6), 'Chops': (0.0, 0.2, 0, 0, 10, 0.7),
    'Stabs': (0.0, 0.3, 0, 10, 20, 0.8), 'Sequences': (0.0, 0.4, 8, 16, 22, 0.6), 'Hits': (0.0, 0.5, 0, 12, 24, 0.8),
}


def style_defaults(category):
    a, r, m, e, s, v = STYLE.get(category, (0.0, 0.4, 0, 0, 22, 0.7))
    return dict(tone=100, attack=knob_for(ATTACK, max(a, 0.001)), release=knob_for(RELEASE, r), motion=m, echo=e, space=s), v


@dataclass
class Zone:
    src: str                 # source audio path
    root: int
    lo: int = 0
    hi: int = 127
    vlo: int = 0
    vhi: int = 127
    tune: float = 0.0
    gain: float = 1.0
    pan: float = 0.0
    start: int = 0
    loop: tuple = None       # (start, end) frames, inclusive end
    xfade: int = 0
    data: object = None      # optional numpy array (frames, ch) instead of reading src
    sr: int = 44100
    end: int = 0             # exclusive end frame for slices (0 = whole file)
    group: int = 0           # choke group
    fixed: bool = False      # no keyboard pitch tracking
    tempo: float = 0.0       # labelled tempo of a loop (tempo_tag snaps the measured tempo to it)


@dataclass
class Patch:
    name: str
    category: str
    zones: list
    gain: float = 1.0
    velocity: float = 0.7
    defaults: dict = field(default_factory=dict)
    oneshot: bool = False


def safe(s):
    return re.sub(r'[^A-Za-z0-9 _.-]', '', s).strip()


class SojuPack:
    def __init__(self, name, accent, credit, motif=None):
        self.name, self.accent, self.credit, self.motif = name, accent, credit, motif
        self.patches = []

    def add_patch(self, name, category, zones, gain=1.0, velocity=None, defaults=None, edge=18, oneshot=False):
        # make sure the top and bottom of the keyboard still sound: stretch the outermost zones up to `edge` semitones
        if zones and edge:
            lo_min = min(z.lo for z in zones); hi_max = max(z.hi for z in zones)
            for z in zones:
                if z.lo == lo_min: z.lo = min(z.lo, max(0, z.root - edge))
                if z.hi == hi_max: z.hi = max(z.hi, min(127, z.root + edge))
        d, v = style_defaults(category)
        if defaults: d.update(defaults)
        self.patches.append(Patch(name, category, zones, gain, v if velocity is None else velocity, d, oneshot))

    def write(self, packs_root, subtype='PCM_16'):
        out = os.path.join(packs_root, safe(self.name))
        shutil.rmtree(out, ignore_errors=True)
        os.makedirs(os.path.join(out, 'samples'), exist_ok=True)
        os.makedirs(os.path.join(out, 'skin'), exist_ok=True)
        written = {}
        pj = []
        for p in self.patches:
            zl = []
            pdir = safe(p.name)
            os.makedirs(os.path.join(out, 'samples', pdir), exist_ok=True)
            for i, z in enumerate(p.zones):
                key = z.src
                if key and key in written:
                    rel = written[key]
                else:
                    if z.data is None:
                        x, sr = sf.read(z.src, always_2d=True, dtype='float32')
                    else:
                        x, sr = z.data, z.sr
                    rel = f'samples/{pdir}/{z.root:03d}_{z.vlo:03d}_{i:02d}.flac'
                    sf.write(os.path.join(out, rel), x, sr, subtype=subtype, format='FLAC')
                    if key: written[key] = rel
                zj = dict(file=rel, root=int(z.root), lo=int(z.lo), hi=int(z.hi), vlo=int(z.vlo), vhi=int(z.vhi))
                if abs(z.tune) > 1e-4: zj['tune'] = round(float(z.tune), 4)
                if abs(z.gain - 1) > 1e-3: zj['gain'] = round(float(z.gain), 4)
                if abs(z.pan) > 1e-3: zj['pan'] = round(float(z.pan), 3)
                if z.start: zj['start'] = int(z.start)
                if z.end: zj['end'] = int(z.end)
                if z.group: zj['group'] = int(z.group)
                if z.tempo: zj['tempo'] = float(z.tempo)
                if z.fixed: zj['fixed'] = True
                if z.loop: zj['loop'] = [int(z.loop[0]), int(z.loop[1])]; zj['xfade'] = int(z.xfade)
                zl.append(zj)
            pd = dict(name=p.name, category=p.category, gain=round(float(p.gain), 4), velocity=round(float(p.velocity), 3),
                      defaults={k: round(float(v), 2) for k, v in p.defaults.items()}, zones=zl)
            if p.oneshot: pd['oneshot'] = True
            pj.append(pd)
        meta = dict(format='soju-pack', version=1, name=self.name, accent=self.accent, credit=self.credit,
                    background='skin/bg.png', patches=pj)
        json.dump(meta, open(os.path.join(out, 'pack.json'), 'w'), indent=1)
        from skin import draw_background
        draw_background(os.path.join(out, 'skin', 'bg.png'), self.accent, self.name, self.motif)
        return out
