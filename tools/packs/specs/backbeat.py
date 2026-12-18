"""Backbeat: Spectrasonics Backbeat (Classic Drumming Series, 1999) - live drummers on vintage kits, pop, rock, funk
and shuffle grooves from 65 to 150 BPM. Grooves come two ways: whole loops (tempo-locked, grouped by tempo, kit after
kit up the keyboard) and Groove Control kits - the groove's main loop cut one hit per key, so it plays at any tempo
and you can replay or rearrange it. Plus the crash, ride, china, splash and sidestick hits."""
import os, re, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from curate import build, D, Source, groove_kits, groove_bands, auto_bands, bank

ISOS = [p for p in ('/root/orbit/src/spec/backa.iso', '/root/orbit/src/spec/backb.iso', '/root/orbit/src/spec/backc.iso')
        if os.path.exists(p) and os.path.getsize(p) > 628e6]
SRC = Source(ISOS)
FIX = {'BUBBLE': 'Bubble', 'REVEREND': 'Reverend', 'SWAT SWNG': 'Swat Swing', 'SWNG SHFT': 'Swing Shift', 'SOLID ROK': 'Solid Rock',
       'BLUES SHF': 'Blues Shuffle', 'STEADY': 'Steady Stream', 'FOUND': 'Foundation', 'GOIN ON': "Goin' On", 'CAT FGHT': 'Cat Fight',
       'ROCK SHF': 'Rock Shuffle', 'MED POP': 'Medium Pop', 'PUSH POP': 'Push Pop'}
KITS = groove_kits(SRC, FIX, skip=r'GC$|^LISTEN')

patches = [dict(zones=f, name=f'Grooves {label} BPM', cat='Groove Sets', defaults=D(tone=100, r=0.06, space=3))
           for label, f, ks in groove_bands(KITS, auto_bands(KITS, per=48))]

# Groove Control: the first sliced loop of each groove (its GC folder follows the groove's loop folder on the disc)
for di, disc in enumerate(SRC.discs):
    last = None
    for part in disc.img.parts:
        for vol in part['volumes']:
            m = re.match(r'\s*(\d{2,3})-(.+?)\s*$', vol['name'])
            if not m: continue
            bpm, raw = int(m.group(1)), ' '.join(m.group(2).split())
            if not raw.endswith('GC'):
                last = (bpm, FIX.get(raw, raw.title())); continue
            if re.search(r'\bB GC$', raw) or not last or last[0] != bpm: continue
            progs = [it[1] for it in vol['items'] if it[0] == 'p']
            if progs:
                patches.append(dict(prog=f'{progs[0]}@{di}', name=f'{last[1]} GC {bpm}', cat='Groove Control', fixed='keep',
                                    oneshot=True, defaults=D(tone=100, r=0.12, space=3)))

HITS = ['BB CRASHES', 'BB CHINA CYM', 'BB RIDES', 'BB SPLASHES'] + [f'BB STICK {i}' for i in range(1, 14)]
patches.append(dict(zones=bank([h for h in HITS if h in SRC.index], first=21, loops=False), name='Cymbals + Sticks',
                    cat='Kits', fixed='keep', oneshot=True, defaults=D(tone=100, r=0.3, space=6)))

SPEC = dict(isos=ISOS, name='Backbeat', accent='#E8B931', motif='rings',
            credit='Spectrasonics Backbeat, Classic Drumming Series (1999), Akai CD-ROMs (archive.org/details/SPEC-AKAICDS)',
            patches=patches)

if __name__ == '__main__':
    build(SPEC)
