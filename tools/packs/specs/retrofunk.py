"""Retro Funk: Spectrasonics Retro Funk (Classic Drumming Series, 2000) - dry, tight 60s/70s funk drumming on vintage
kits, 75 to 150 BPM, hi-fi and lo-fi. Whole loops (tempo-locked, grouped by tempo) and Groove Control kits (each groove's
main loop cut one hit per key), plus a menu of old-record vinyl noises."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from curate import build, D, Source
import classic_drumming

ISOS = [p for p in ('/root/orbit/src/spec/retroa.iso', '/root/orbit/src/spec/retrob.iso') if os.path.exists(p) and os.path.getsize(p) > 628e6]
SRC = Source(ISOS)
FIX = {'FUNKEDUP': 'Funked Up', 'S.CENTRL': 'South Central', 'FNKITEER': 'Funkiteer', 'COOL AID': 'Cool Aid',
       'OLSCHOOL': 'Ol School', 'ABOVEAVG': 'Above Average', 'TUDE HF': 'Tude Hi-Fi', 'TUDE LF': 'Tude Lo-Fi',
       'JUNKFUNK': 'Junk Funk', 'LIVNLARG': 'Livin Large', 'CHOPWOOD': 'Chop Wood', 'TWOFUNKY': 'Two Funky', 'SEIZURE': 'Seizure Salad'}
patches = classic_drumming.patches(SRC, FIX, per=34)
if 'VINYL MENU' in SRC.index:
    patches.append(dict(prog='VINYL MENU', name='Vinyl Noises', cat='FX', fixed='keep', defaults=D(tone=100, r=0.3, space=0)))

SPEC = dict(isos=ISOS, name='Retro Funk', accent='#B5492F', motif='rings',
            credit='Spectrasonics Retro Funk, Classic Drumming Series (2000), Akai CD-ROMs (archive.org/details/SPEC-AKAICDS)',
            patches=patches)

if __name__ == '__main__':
    build(SPEC)
