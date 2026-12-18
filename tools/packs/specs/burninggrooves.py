"""Burning Grooves: Spectrasonics Burning Grooves (1996) - big live drum kits played hard: rock, funk, reggae and
shuffle grooves at every tempo, in hi-fi, room, compressed and lo-fi versions, with the no-snare (NS) and no-kick (NK)
mixes to build your own. Kits are grouped by tempo, one after another up the keyboard from C2, every loop locked to the host tempo."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from curate import build, D, Source, groove_kits, groove_bands, auto_bands

ISOS = [p for p in ('/root/orbit/src/spec/burna.iso', '/root/orbit/src/spec/burnb.iso') if os.path.exists(p) and os.path.getsize(p) > 560e6]
FIX = {'DELIBERAT': 'Deliberate', 'REGGAEWET': 'Reggae Wet', 'REGGAEDRY': 'Reggae Dry', 'ALLOUTWAR': 'All Out War',
       'HALF+HALF': 'Half + Half', 'THIK SOCK': 'Thick Socks', 'ICE SHUFF': 'Iced Shuffle', 'PUSHSHOVE': 'Push + Shove',
       'FNKBOLERO': 'Funk Bolero', 'JOHN COMP': 'Old John Comp', 'JOHN ROOM': 'Old John Room', 'I. CRUNCH': 'Indo Crunch',
       'SPACEROCK': 'Space Rocks', 'WHACKFACT': 'Whack Factory', 'HEAD LOFI': 'Head Pop Lofi', 'HEAD COMP': 'Head Pop Comp',
       'SPLATTUDE': 'Splattitude', 'SLOW ROLL': 'Slow Roller', 'DEVASTATE': 'Devastated', 'HIGH SLAM': 'Higher Slam'}

KITS = groove_kits(Source(ISOS), FIX)
# about 50-60 loops a patch: the kits follow each other up the keyboard from C2 in tempo order, each loop locked to its own tempo
patches = [dict(zones=f, name=f'Grooves {label} BPM', cat='Groove Sets', defaults=D(tone=100, r=0.06, space=3))
           for label, f, ks in groove_bands(KITS, auto_bands(KITS))]

# disc B: the kits the grooves were played on, multi-velocity, GM-mapped from B0 (hi-hats choke each other)
KITS_B = [('SLAM KIT', 'Slam Kit'), ('MADNESS KIT', 'Madness Kit'), ('PUNCHY KIT', 'Punchy Kit'), ('FUNKROCK KIT', 'Funk Rock Kit'),
          ('DRY KIT 1', 'Dry Kit I'), ('DRY KIT 2', 'Dry Kit II'), ('DRY KIT 3', 'Dry Kit III'), ('DRY KIT 4', 'Dry Kit IV'),
          ('NATURAL KIT1', 'Natural Kit I'), ('NATURAL KIT2', 'Natural Kit II'), ('NATURAL KIT3', 'Natural Kit III'),
          ('NATURAL KIT4', 'Natural Kit IV'), ('ROCK-ON KIT', 'Rock-On Kit'), ('TRASHY BASHY', 'Trashy Bashy'),
          ('HIT ME KIT', 'Hit Me Kit'), ('GRUNGE KIT', 'Grunge Kit'), ('SLAM BALLAD', 'Slam Ballad Kit'),
          ('PICC. BALLAD', 'Piccolo Ballad Kit'), ('VERBY KIT', 'Verby Kit'), ('WET WHACKER', 'Wet Whacker'),
          ('WARM+FAT KIT', 'Warm + Fat Kit'), ('WARM BALLAD', 'Warm Ballad Kit'), ('LO-FI 1', 'Lo-Fi Kit I'), ('LO-FI 2', 'Lo-Fi Kit II'),
          ('LO-FI 3', 'Lo-Fi Kit III'), ('LO-FI 4', 'Lo-Fi Kit IV'), ('MICROMANIC', 'Micromanic Kit'), ('KLANKY KIT', 'Klanky Kit')]


def gm_kit(prog):
    def f(src):
        zs = src.zones(prog)
        for z in zs:
            if z.lo in (42, 44, 46) and z.hi in (42, 44, 46): z.group = 1
        return zs
    return f


if any(i.endswith('burnb.iso') for i in ISOS):
    patches += [dict(zones=gm_kit(f'{p}@1'), name=n, cat='Drum Kits', fixed='keep', oneshot=True, velocity=0.6,
                     defaults=D(tone=100, r=0.25, space=4)) for p, n in KITS_B]

SPEC = dict(isos=ISOS, name='Burning Grooves', accent='#FF5A1F', motif='rings',
            credit='Spectrasonics Burning Grooves (1996), Akai CD-ROMs (archive.org/details/SPEC-AKAICDS)', patches=patches)

if __name__ == '__main__':
    build(SPEC)
