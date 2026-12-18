"""Convert the user's Orbit Decent Sampler libraries (.dspreset + WAV) into soju packs.
Zones, velocity splits, loops, tuning, start offsets and layer volumes carry over; each layer becomes stacked zones."""
import glob, math, os, re, sys, zipfile
import xml.etree.ElementTree as ET
import numpy as np, soundfile as sf
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from sojupack import SojuPack, Zone, knob_for, RELEASE, ATTACK
from analysis import rms_db

ZIPS = os.environ.get('ORBIT_ZIPS', '/mnt/user-data/uploads/Music/Orbit Sources')
WORK = os.environ.get('ORBIT_WORK', '/root/orbit/orbit_src')
OUT = os.environ.get('PACKS_OUT', '/root/orbit/soju-packs')

LIBS = {  # library folder -> (pack name, accent, motif)
    'Orbit': ('Orbit', '#85E5C5', 'rings'),
    'Orbit Afterhours': ('Orbit Afterhours', '#FFB783', 'rings'),
    'Orbit Atlas': ('Orbit Atlas', '#FB9CAD', 'rings'),
    'Orbit Studio': ('Orbit Studio', '#88D9FB', 'rings'),
    'Orbit-Recorded-Keys (1)': ('Orbit Recorded Keys', '#83DACA', 'keys'),
}
CREDIT = 'Orbit by Tushar · built from Internet Archive sample CDs (sources listed in the "Sample CDs by platform" sheet)'


def category_for(rel, preset_root):
    parts = rel.split('/')
    if len(parts) > 2:
        return re.sub(r'^\d+\s+', '', parts[1])          # "01 Keys" -> "Keys"
    labels = [e for e in preset_root.find('ui').find('tab') if e.tag == 'label']
    badge = labels[2].get('text', '') if len(labels) > 2 else ''
    if badge and badge.upper() not in ('SINGLE', 'DUAL'):
        return badge.title()
    name = os.path.basename(rel)
    for cat, rx in [('Pianos', r'piano|grand|upright'), ('Electric Pianos', r'rhodes|wurli|tines|ep\b|electric|suitcase|velour|porcelain|neon fm|fm'),
                    ('Organs', r'organ|chapel'), ('Strings', r'string|cello|violin'), ('Brass', r'brass|horn'), ('Bass', r'bass'),
                    ('Pads', r'pad|ceiling|garden|halo|sky|horizon'), ('Plucked', r'harp|koto|pluck|guitar|wire|clav')]:
        if re.search(rx, name, re.I):
            return cat
    return 'Sounds'


def convert_preset(path):
    root = ET.parse(path).getroot()
    G = root.find('groups')
    base = os.path.dirname(path)
    att = float(G.get('attack', 0.002)); rel = float(G.get('release', 0.3))
    zones = []
    for g in G.findall('group'):
        gv = float(g.get('volume', 1))
        for s in g.findall('sample'):
            f = os.path.normpath(os.path.join(base, s.get('path')))
            if not os.path.exists(f):
                continue
            v = s.get('volume')
            sv = 1.0
            if v:
                sv = 10 ** (float(v[:-2]) / 20) if v.lower().endswith('db') else float(v)
            z = Zone(src=f, root=int(float(s.get('rootNote', 60))), lo=int(float(s.get('loNote', 0))), hi=int(float(s.get('hiNote', 127))),
                     vlo=int(float(s.get('loVel', 1))) if s.get('loVel') else 0, vhi=int(float(s.get('hiVel', 127))),
                     tune=float(s.get('tuning', 0) or 0), gain=gv * sv, start=int(float(s.get('start', 0) or 0)))
            if z.vlo <= 1: z.vlo = 0
            if s.get('loopEnabled') == 'true' and s.get('loopStart') and s.get('loopEnd'):
                ls, le = int(float(s.get('loopStart'))), int(float(s.get('loopEnd')))
                if le > ls:
                    z.loop = (ls, le)
                    z.xfade = int(float(s.get('loopCrossfade', 0) or 0)) or int(min(0.01 * 44100, 0.1 * (le - ls), ls))
            zones.append(z)
    # reverb / tone defaults from the preset's effects
    fx = {e.get('type'): e for e in root.find('effects')} if root.find('effects') is not None else {}
    space = 20
    if 'reverb' in fx:
        space = int(min(100, float(fx['reverb'].get('wetLevel', 0.1)) / 0.36 * 100 * 0.8))
    return zones, dict(attack=knob_for(ATTACK, max(att, 0.001)), release=knob_for(RELEASE, max(rel, 0.04)), space=space)


def level(zones):
    top = [z for z in zones if z.vhi >= 120] or zones
    mids = sorted(top, key=lambda z: abs(z.root - 60))[:3]
    vals, peak = [], 0.0
    for z in mids:
        x, sr = sf.read(z.src, always_2d=True, dtype='float32')
        vals.append(rms_db(x[z.start + int(0.05 * sr): z.start + int(1.0 * sr)]) + 20 * math.log10(max(z.gain, 1e-6)))
    for z in zones[:: max(1, len(zones) // 12)]:
        x, _ = sf.read(z.src, always_2d=True, dtype='float32'); peak = max(peak, float(np.abs(x).max()) * z.gain)
    med = float(np.median(vals)) if vals else -20
    return min(10 ** ((-20 - med) / 20), 0.45 / max(peak, 1e-3), 4.0)


def main():
    os.makedirs(WORK, exist_ok=True)
    for zf in sorted(glob.glob(ZIPS + '/src-*.zip')):
        with zipfile.ZipFile(zf) as z:
            z.extractall(WORK)
    for lib, (pname, accent, motif) in LIBS.items():
        d = os.path.join(WORK, lib)
        if not os.path.isdir(d):
            print('missing', lib); continue
        pk = SojuPack(pname, accent, CREDIT, motif=motif)
        for f in sorted(glob.glob(d + '/**/*.dspreset', recursive=True)):
            rel = os.path.relpath(f, WORK)
            zones, defaults = convert_preset(f)
            if not zones: continue
            cat = category_for(rel, ET.parse(f).getroot())
            name = re.sub(r'^\d+\s+', '', os.path.basename(f)[:-9])
            pk.add_patch(name, cat, zones, gain=level(zones), defaults=defaults)
        print(pk.write(OUT), len(pk.patches), 'patches')


if __name__ == '__main__':
    main()
