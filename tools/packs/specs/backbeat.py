"""Backbeat: Spectrasonics Backbeat (Classic Drumming Series, 1999) - live drummers on vintage kits, pop, rock, funk
and shuffle grooves from 65 to 150 BPM. Grooves come two ways: whole loops (tempo-locked, grouped by tempo, kit after
kit up the keyboard) and Groove Control kits - the groove's main loop cut one hit per key, so it plays at any tempo
and you can replay or rearrange it. Plus the crash, ride, china, splash and sidestick hits."""
import os, re, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from curate import build, D, Source, bank
import classic_drumming

ISOS = [p for p in ('/root/orbit/src/spec/backa.iso', '/root/orbit/src/spec/backb.iso', '/root/orbit/src/spec/backc.iso')
        if os.path.exists(p) and os.path.getsize(p) > 628e6]
SRC = Source(ISOS)
FIX = {'BUBBLE': 'Bubble', 'REVEREND': 'Reverend', 'SWAT SWNG': 'Swat Swing', 'SWNG SHFT': 'Swing Shift', 'SOLID ROK': 'Solid Rock',
       'BLUES SHF': 'Blues Shuffle', 'STEADY': 'Steady Stream', 'FOUND': 'Foundation', 'GOIN ON': "Goin' On", 'CAT FGHT': 'Cat Fight',
       'ROCK SHF': 'Rock Shuffle', 'MED POP': 'Medium Pop', 'PUSH POP': 'Push Pop'}
patches = classic_drumming.patches(SRC, FIX)

HITS = ['BB CRASHES', 'BB CHINA CYM', 'BB RIDES', 'BB SPLASHES'] + [f'BB STICK {i}' for i in range(1, 14)]
patches.append(dict(zones=bank([h for h in HITS if h in SRC.index], first=21, loops=False), name='Cymbals + Sticks',
                    cat='Kits', fixed='keep', oneshot=True, defaults=D(tone=100, r=0.3, space=6)))

SPEC = dict(isos=ISOS, name='Backbeat', accent='#E8B931', motif='rings',
            credit='Spectrasonics Backbeat, Classic Drumming Series (1999), Akai CD-ROMs (archive.org/details/SPEC-AKAICDS)',
            patches=patches)

if __name__ == '__main__':
    build(SPEC)
