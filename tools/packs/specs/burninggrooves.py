"""Burning Grooves: Spectrasonics Burning Grooves (1996) - big live drum kits played hard: rock, funk, reggae and
shuffle grooves at every tempo, in hi-fi, room, compressed and lo-fi versions, with the no-snare (NS) and no-kick (NK)
mixes to build your own. Kits are grouped by tempo, one after another up the keyboard from C2, every loop locked to the host tempo."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from curate import build, D, Source, groove_kits, groove_bands

ISOS = [p for p in ('/root/orbit/src/spec/burna.iso', '/root/orbit/src/spec/burnb.iso') if os.path.exists(p) and os.path.getsize(p) > 560e6]
FIX = {'DELIBERAT': 'Deliberate', 'REGGAEWET': 'Reggae Wet', 'REGGAEDRY': 'Reggae Dry', 'ALLOUTWAR': 'All Out War',
       'HALF+HALF': 'Half + Half', 'THIK SOCK': 'Thick Socks', 'ICE SHUFF': 'Iced Shuffle', 'PUSHSHOVE': 'Push + Shove',
       'FNKBOLERO': 'Funk Bolero', 'JOHN COMP': 'Old John Comp', 'JOHN ROOM': 'Old John Room', 'I. CRUNCH': 'Indo Crunch',
       'SPACEROCK': 'Space Rocks', 'WHACKFACT': 'Whack Factory', 'HEAD LOFI': 'Head Pop Lofi', 'HEAD COMP': 'Head Pop Comp',
       'SPLATTUDE': 'Splattitude', 'SLOW ROLL': 'Slow Roller', 'DEVASTATE': 'Devastated', 'HIGH SLAM': 'Higher Slam'}

BANDS = [(56, 66), (69, 77), (78, 85), (86, 90), (91, 93), (94, 99), (100, 104), (105, 110), (112, 117), (118, 125),
         (126, 131), (135, 158), (161, 218)]
# about 50-60 loops a patch: the kits follow each other up the keyboard from C2 in tempo order, each loop locked to its own tempo
patches = [dict(zones=f, name=f'Grooves {label} BPM', cat='Groove Sets', defaults=D(tone=100, r=0.06, space=3))
           for label, f, ks in groove_bands(groove_kits(Source(ISOS), FIX), BANDS)]

SPEC = dict(isos=ISOS, name='Burning Grooves', accent='#FF5A1F', motif='rings',
            credit='Spectrasonics Burning Grooves (1996), Akai CD-ROMs (archive.org/details/SPEC-AKAICDS)', patches=patches)

if __name__ == '__main__':
    build(SPEC)
