"""Liquid Grooves: Spectrasonics Liquid Grooves (Eric Persing, 1997), Akai S1000 CDs A + B.
Live, organic, rolling grooves -- WaveDrum, hand percussion, brushes, shakers -- recorded as construction kits.
Each kit is one patch: every distinct loop of the kit on its own key from C2 up (full mixes first, then the
remixes and the individual parts), all locked to the host tempo, so you can layer and mute parts as you play."""
import os, re, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from curate import build, D, bank, Source

ISOS = [os.environ.get('LG_A', '/root/orbit/src/spec/liquida.iso'), os.environ.get('LG_B', '/root/orbit/src/spec/liquidb.iso')]
ISOS = [i for i in ISOS if os.path.exists(i) and os.path.getsize(i) > 600_000_000]

FIX = {'MYSTEROUS': 'Mysterious', 'SANDCASTL': 'Sand Castle', 'LAYITDOWN': 'Lay It Down', 'LIQUID BR': 'Liqui-Brush',
       'ULTRACRUI': 'Ultracruise', 'SMOOTHSTX': 'Smooth Stix', 'AF.PLANET': 'Afro Planet', 'SW.CYMBAL': 'Swing Cymbal',
       'CAVERN SW': 'Cavern Swing', 'ABORIGINL': 'Aboriginal', 'AF.SHUFFL': 'Afro Shuffle', 'BR.SHUFF': 'Brush Shuffle',
       'CLASSBOB': 'Class Bob', 'RESOSOUL': 'Resosoul', 'SWINGTOMS': 'Swing Toms', 'SOUL BOB': 'Soul Bob'}


def kits():
    src = Source(ISOS)
    out, seen = [], set()
    for di, disc in enumerate(src.discs):
        for part in disc.img.parts:
            for vol in part['volumes']:
                m = re.match(r'\s*(\d{2,3})\s+(.+?)\s*$', vol['name'])
                if not m: continue
                bpm, raw = int(m.group(1)), m.group(2)
                if raw in seen: continue
                seen.add(raw)
                progs = [it[1] for it in vol['items'] if it[0] == 'p']
                # single-loop mixes first, then the key-mapped kit programs (their extra parts land after)
                singles = [p for p in progs if not re.search(r'ELEMENTS|REMIXES', p)][1:]
                multis = [progs[0]] + [p for p in progs if re.search(r'ELEMENTS|REMIXES', p)]
                order = [f'{p}@{di}' for p in singles + multis]
                name = FIX.get(raw.strip(), raw.strip().title())
                out.append((bpm, name, order))
    return sorted(out)


patches = []
for bpm, name, order in kits():
    patches.append(dict(zones=bank(order, first=36), name=f'{name} {bpm}', cat='Groove Sets',
                        defaults=D(tone=100, r=0.06, space=5)))

SPEC = dict(isos=ISOS, name='Liquid Grooves', accent='#2FB8E0', motif='waves',
            credit='Spectrasonics Liquid Grooves (1997), Akai CD-ROMs A + B (archive.org/details/SPEC-AKAICDS)',
            patches=patches)

if __name__ == '__main__':
    build(SPEC)
