"""Matrix 12 pack: Oberheim Matrix-12 multisamples (Syntec Wall of Sounds Vol. 5, archive.org item syntec-wall-of-sounds-5).
Roots and loops come from each WAV's smpl chunk; tuning checked with YIN; zone levels balanced."""
import glob, json, math, os, re, sys
import numpy as np, soundfile as sf
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from sojupack import SojuPack, Zone
from analysis import read_smpl, name_to_midi, rms_db, zones, check_pitch

SRC = os.environ.get('M12_SRC', '/root/orbit/src/matrix12')
OUT = os.environ.get('PACKS_OUT', '/root/orbit/soju-packs')

P = {
 'M12 Big Synth': ('Big Synth', 'Synths'), 'M12 Brass 1': ('Brass I', 'Brass'), 'M12 Brass 1 8va': ('Brass I Low', 'Brass'),
 'M12 Brass 2': ('Brass II', 'Brass'), 'M12 Brass 2 8va': ('Brass II Low', 'Brass'), 'M12 BrassPad 1': ('Brass Pad I', 'Brass'),
 'M12 BrassPad 2': ('Brass Pad II', 'Brass'), 'M12 StabBrass': ('Stab Brass', 'Brass'),
 'M12 DeepMix1&2': ('Deep Mix', 'Pads'), 'M12 DeepSpace1': ('Deep Space I', 'Pads'), 'M12 DeepSpace2': ('Deep Space II', 'Pads'),
 'M12 DeepSpace3': ('Deep Space III', 'Pads'), 'M12 DeepSpace4': ('Deep Space IV', 'Pads'), 'M12 DeepSpace5': ('Deep Space V', 'Pads'),
 'M12 DeepSpace6': ('Deep Space VI', 'Pads'), 'M12 SynthPad 1': ('Synth Pad I', 'Pads'), 'M12 SynthPad 2': ('Synth Pad II', 'Pads'),
 'M12 SynthPad 3': ('Synth Pad III', 'Pads'), 'M12 SynthPad 4': ('Synth Pad IV', 'Pads'), 'M12 SynthPad 5': ('Synth Pad V', 'Pads'),
 'M12 Soundtrack1': ('Soundtrack I', 'Pads'), 'M12 Soundtrack2': ('Soundtrack II', 'Pads'),
 'M12 StrgsBright': ('Strings Bright', 'Strings'), 'M12 StrgsMellow': ('Strings Mellow', 'Strings'), 'M12 StrgsPad 1': ('String Pad I', 'Strings'),
 'M12 StrgsPad 2': ('String Pad II', 'Strings'), 'M12 StrgsPad 3': ('String Pad III', 'Strings'), 'M12 Orchestra1': ('Orchestra I', 'Strings'),
 'M12 Orchestra2': ('Orchestra II', 'Strings'),
 'M12 GoodVox 1': ('Good Vox I', 'Voices'), 'M12 GoodVox 2': ('Good Vox II', 'Voices'), 'M12 GoodVoxMix': ('Good Vox Mix', 'Voices'),
 'M12 VoicePad1': ('Voice Pad I', 'Voices'), 'M12 VoicePad2': ('Voice Pad II', 'Voices'), 'M12 VoicePad3': ('Voice Pad III', 'Voices'),
 'M12 SoloSynth1': ('Solo Synth I', 'Leads'), 'M12 SoloSynth2': ('Solo Synth II', 'Leads'), 'M12 SoloSynth3': ('Solo Synth III', 'Leads'),
 'M12 Mr.Glide': ('Mr Glide', 'Leads'), 'M12 Razz': ('Razz', 'Leads'), 'M12 Saga Humble': ('Saga Humble', 'Leads'),
 'M12 Synth 1': ('Synth I', 'Synths'), 'M12 Synth 2': ('Synth II', 'Synths'), 'M12 GameOrgan1': ('Game Organ I', 'Synths'),
 'M12 GameOrgan2': ('Game Organ II', 'Synths'), 'M12 The Jump': ('The Jump', 'Synths'),
}
BASSES = {'Bass I': r'^[A-G]#?\d\.wav$', 'Bass II': r'\(1\)\.wav$', 'Bass III': r'\(2\)\.wav$', 'Emax Bass': r'EMAX II\.wav$'}


def folder_map():
    return {re.sub(r'\s*X$', '', os.path.basename(d)).strip(): d for d in glob.glob(SRC + '/M12 *')}


def patch_zones(files, root_shift=0):
    items = []
    for f in files:
        x, sr = sf.read(f, always_2d=True, dtype='float32')
        unity, loops = read_smpl(f)
        root = (unity or name_to_midi(re.split(r'[ (]', os.path.basename(f)[:-4])[0])) + root_shift
        loop = loops[0] if loops and loops[0][1] < len(x) and loops[0][1] > loops[0][0] else None
        a, b = loop if loop else (int(0.2 * sr), min(len(x), int(1.2 * sr)))
        fine = check_pitch(x, sr, root, a)
        items.append(dict(f=f, root=root, loop=loop, rms=rms_db(x[a:b]), peak=float(np.abs(x).max()), fine=fine, sr=sr))
    items.sort(key=lambda d: d['root'])
    med = float(np.median([d['rms'] for d in items]))
    peak = max(d['peak'] for d in items)
    gain = min(10 ** ((-20 - med) / 20), 0.5 / peak, 2.5)
    zs = zones([d['root'] for d in items], 0, 127)
    out = []
    for i, (d, (r, lo, hi)) in enumerate(zip(items, zs)):
        if i == 0: lo = max(lo, r - 30)
        if i == len(zs) - 1: hi = min(hi, r + 30)
        corr = max(-4.0, min(4.0, (med - d['rms']) / 2))
        z = Zone(src=d['f'], root=d['root'], lo=lo, hi=hi, gain=10 ** (corr / 20),
                 tune=(-d['fine'] / 100 if d['fine'] is not None and 15 <= abs(d['fine']) <= 60 else 0.0))
        if d['loop']:
            ls, le = d['loop']
            z.loop = (ls, le); z.xfade = int(min(0.12 * d['sr'], 0.2 * (le - ls), ls))
        out.append(z)
    return out, gain


def main():
    pk = SojuPack('Matrix 12', '#FFB35C', 'Oberheim Matrix-12 multisamples · Syntec Wall of Sounds Vol. 5 (archive.org/details/syntec-wall-of-sounds-5)', motif='waves')
    fm = folder_map()
    for key, (name, cat) in P.items():
        zs, g = patch_zones(sorted(glob.glob(fm[key] + '/*.wav')))
        pk.add_patch(name, cat, zs, gain=g)
    d = fm['M12 Basses 1-4']
    for nm, rx in BASSES.items():
        # these bass programs sound an octave below their labelled root (energy sits at f/2), so map them by ear
        zs, g = patch_zones(sorted(f for f in glob.glob(d + '/*.wav') if re.search(rx, os.path.basename(f))), root_shift=-12)
        pk.add_patch(nm, 'Basses', zs, gain=g)
    print(pk.write(OUT), len(pk.patches), 'patches')


if __name__ == '__main__':
    main()
