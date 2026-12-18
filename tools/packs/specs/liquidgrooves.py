"""Liquid Grooves: Spectrasonics Liquid Grooves (Eric Persing, 1997), Akai S1000 CDs A + B.
Live, organic, rolling grooves -- WaveDrum, hand percussion, brushes, shakers -- recorded as construction kits.
Each kit is one patch: every distinct loop of the kit on its own key from C2 up (full mixes first, then the
remixes and the individual parts), all locked to the host tempo, so you can layer and mute parts as you play."""
import os, re, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from curate import build, D, bank, Source, groove_kits

ISOS = [os.environ.get('LG_A', '/root/orbit/src/spec/liquida.iso'), os.environ.get('LG_B', '/root/orbit/src/spec/liquidb.iso')]
ISOS = [i for i in ISOS if os.path.exists(i) and os.path.getsize(i) > 600_000_000]

FIX = {'MYSTEROUS': 'Mysterious', 'SANDCASTL': 'Sand Castle', 'LAYITDOWN': 'Lay It Down', 'LIQUID BR': 'Liqui-Brush',
       'ULTRACRUI': 'Ultracruise', 'SMOOTHSTX': 'Smooth Stix', 'AF.PLANET': 'Afro Planet', 'SW.CYMBAL': 'Swing Cymbal',
       'CAVERN SW': 'Cavern Swing', 'ABORIGINL': 'Aboriginal', 'AF.SHUFFL': 'Afro Shuffle', 'BR.SHUFF': 'Brush Shuffle',
       'CLASSBOB': 'Class Bob', 'RESOSOUL': 'Resosoul', 'SWINGTOMS': 'Swing Toms', 'SOUL BOB': 'Soul Bob'}


patches = []
for bpm, name, order in groove_kits(Source(ISOS), FIX):
    patches.append(dict(zones=bank(order, first=36), name=f'{name} {bpm}', cat='Groove Sets',
                        defaults=D(tone=100, r=0.06, space=5)))

HITS = [('WD MENU 1', 'WaveDrum Hits I'), ('WD MENU 2', 'WaveDrum Hits II'), ('LG DRUM MENU', 'Liquid Drum Kit'),
        ('LG PRC MENU1', 'Percussion Hits I'), ('LG PRC MENU2', 'Percussion Hits II'), ('CONGAS+BGOS', 'Congas + Bongos'),
        ('ETHNIC DRUMS', 'Ethnic Drums'), ('POTS + PANS', 'Pots + Pans'), ('METALS', 'Metals'), ('BR.TIMBALES', 'Brush Timbales'),
        ('SHAKE IT UP', 'Shakers')]
if len(ISOS) > 1:
    patches += [dict(prog=f'{p}@1', name=n, cat='Kits', fixed='keep', oneshot=True, defaults=D(tone=100, r=0.2, space=6))
                for p, n in HITS]

SPEC = dict(isos=ISOS, name='Liquid Grooves', accent='#2FB8E0', motif='waves',
            credit='Spectrasonics Liquid Grooves (1997), Akai CD-ROMs A + B (archive.org/details/SPEC-AKAICDS)',
            patches=patches)

if __name__ == '__main__':
    build(SPEC)
