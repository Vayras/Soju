"""Darkness and Light: Spectrasonics Distorted Reality 2 (1997), two Akai S1000 CD-ROMs.
The light half: shimmer, chimes, slow vistas. The dark half: drones, fuzz, metal, sci-fi and low-life basses."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from curate import build, D, bank


def tex(prog, name, cat='Atmospheres', **kw):
    d = dict(prog=prog, name=name, cat=cat, octfix=False, shift=0,
             defaults=D(tone=kw.pop('tone', 84), a=kw.pop('a', 0.5), r=kw.pop('r', 3.0), motion=kw.pop('motion', 14),
                        echo=kw.pop('echo', 14), space=kw.pop('space', 50)))
    d.update(kw); return d


LIGHT = [('ANTICIPATION', 'Anticipation'), ('REM SLEEP', 'REM Sleep'), ('VAPOR CHIMES', 'Vapor Chimes'), ('ALOFT HI', 'Aloft'),
         ('FAIRY DUST', 'Fairy Dust'), ('GLINTING', 'Glinting'), ('ILLUMINATI', 'Illuminati'), ('IRIDESCENCE', 'Iridescence'),
         ('LIQUID CROWN', 'Liquid Crown'), ('PARADISE', 'Paradise'), ('LUMINIZE', 'Luminize'), ('MOONBEAMS 1', 'Moonbeams'),
         ('EVAPORATE', 'Evaporate'), ('VELVET ENO', 'Velvet Eno'), ('BARRIER REEF', 'Barrier Reef'), ('DAWNING', 'Dawning'),
         ('DAYBREAK', 'Daybreak'), ('SPHERES', 'Spheres'), ('REVERSPHERES', 'Reverspheres'), ('SONAR CHORD', 'Sonar Chord'),
         ('ECLIPSE', 'Eclipse'), ('SEA LIFE', 'Sea Life'), ('FATHOMS', 'Fathoms'), ('REFLECTION', 'Reflection'),
         ('VISTA LUNA', 'Vista Luna'), ('SCUBA STRING', 'Scuba String'), ('CALLIOPAD', 'Calliopad'), ('TENSING PAD', 'Tensing Pad'),
         ('TWILIGHT', 'Twilight'), ('QUINTESSENCE', 'Quintessence'), ('WAILING PAD', 'Wailing Pad')]
DARK = [('WHISPERTONES', 'Whispertones'), ('FUZZCLARINET', 'Fuzz Clarinet'), ('UNSETTLED', 'Unsettled'),
        ('SPECTRASCOPE', 'Spectrascope'), ('DISYNERGY', 'Disynergy'), ('RADIOHARP', 'Radio Harp'), ('SCRAPE CHORD', 'Scrape Chord'),
        ('BEHEMOTH', 'Behemoth'), ('ABYSSAL', 'Abyssal'), ('ERASERHEAD', 'Eraserhead'), ('NIGHTGASP', 'Nightgasp'),
        ('HORRID STRNG', 'Horrid Strings'), ('THROAT RIVER', 'Throat River'), ('INTERLOPER', 'Interloper'), ('UNSTABLE', 'Unstable')]
DRONES = [('FOREBODING', 'Foreboding'), ('GURGLE', 'Gurgle'), ('LATHE', 'Lathe'), ('CLANDESTINE', 'Clandestine'),
          ('FORBIDDEN', 'Forbidden'), ('GYROSCOPE', 'Gyroscope'), ('SENTRY', 'Sentry'), ('SINISTER', 'Sinister'),
          ('SATURN RINGS', 'Saturn Rings'), ('DROWNING', 'Drowning'), ('WAILING WALL', 'Wailing Wall'), ('TOTEM', 'Totem'),
          ('DARK BROOD', 'Dark Brood'), ('MENACE', 'Menace'), ('SHANGRI-LA', 'Shangri-La'), ('PERELANDRA', 'Perelandra'),
          ('SQUALOR DRON', 'Squalor Drone')]
BELLS = [('TINNIBULUM', 'Tinnibulum'), ('MICROCHIMES', 'Microchimes'), ('BELFRY', 'Belfry'), ('OCEAN CHIMES', 'Ocean Chimes'),
         ('CARILLON', 'Carillon'), ('GLASSIAN', 'Glassian'), ('INNOCENCE', 'Innocence'), ('CHIMUS', 'Chimus'),
         ('DEATH TOLL', 'Death Toll'), ('RESOGONG', 'Resogong'), ('PINGONG', 'Pingong'), ('BOWED GONG', 'Bowed Gong'),
         ('VISCOUS GONG', 'Viscous Gong'), ('STARCHIMES', 'Star Chimes'), ('MILKYBELLS', 'Milky Bells'), ('WATER TUNE', 'Water Tune')]
FUZZ = [('FUZZ TONES', 'Fuzz Tones'), ('ANGUISH PAD', 'Anguish Pad'), ('SPACE MAMMAL', 'Space Mammal'),
        ('FUZZERIDOO 1', 'Fuzzeridoo'), ('BLOWOUT', 'Blowout'), ('LIVING SIREN', 'Living Siren'), ('SAVAGE MOOG', 'Savage Moog'),
        ('BRUTAL MOOG', 'Brutal Moog'), ('MIDNITERAIL1', 'Midnite Rail')]
BASS = [('DEEP SPACEBS', 'Deep Space Bass'), ('SFM BASS', 'SFM Bass'), ('SFM FUZZ BS', 'SFM Fuzz Bass'), ('SUBTERRANIA', 'Subterrania'),
        ('BLOWZY BASS', 'Blowzy Bass'), ('WOWZY BASS', 'Wowzy Bass'), ('KICKIN BASS', 'Kickin Bass')]

patches = []
patches += [tex(p, n) for p, n in LIGHT]
patches += [tex(p, n, cat='Dark', tone=80, space=46) for p, n in DARK]
patches += [tex(p, n, cat='Drones', a=1.2, r=4.0, motion=10, echo=10, space=50) for p, n in DRONES]
patches += [tex(p, n, cat='Bells', a=0.0, r=2.6, motion=6, echo=16, space=44, relfix=True) for p, n in BELLS]
patches += [tex(p, n, cat='Fuzz', tone=78, a=0.0, r=0.8, motion=6, echo=16, space=28) for p, n in FUZZ]
patches += [dict(prog=p, name=n, cat='Basses', defaults=D(tone=76, r=0.2, space=6)) for p, n in BASS]
patches += [
    dict(zones=bank(['DARK THUD', 'BRYT THUD', 'LO-FI THUD', 'SLIDER', 'INSURRECTION', 'RESOUND', 'WHALETAIL',
                     'SONIC BOOM 1', 'SONIC BOOM 2', 'EARTH KIK', 'WINDY THUD', 'LOG LUMP'], loops=False),
         name='Moody Hits', cat='Hits', oneshot=True, defaults=D(r=0.5, echo=10, space=36)),
    dict(zones=bank(['RETRO HIT 1', 'RETRO HIT 2', 'RETRO HIT 3', 'RETRO HIT 4', 'RETRO HIT 5', 'RETRO HIT 6', 'RETRO HIT 7',
                     'SLAMDUNKER', 'STRIKEWHISTL', 'BLASTER', 'ROCKET BRASS', 'THUMPKIN', 'VENGEANCE', 'BETRAYAL',
                     'DOMINATION'], loops=False),
         name='Force Hits', cat='Hits', oneshot=True, defaults=D(r=0.5, echo=12, space=34)),
    dict(zones=bank(['SPIN GONG 1', 'SPIN GONG 2', 'METALCLUSTER', 'METAL DROP', 'CLANGORE 1', 'CLANGORE 2', 'LACERATION',
                     'CHAINED', 'MOOG SPLAT 1', 'MOOG SPLAT 2', 'MOOG SLINKY', 'DOME SPIKE'], loops=False),
         name='Metal Hits', cat='Hits', oneshot=True, defaults=D(r=0.5, echo=10, space=36)),
    dict(prog='CRAZE DRUM 1', name='Craze Drums', cat='Kits', fixed='keep', oneshot=True, defaults=D(r=0.2, space=12)),
    dict(prog='LO-TEK BITS1', name='Lo-Tek Bits', cat='Kits', fixed='keep', oneshot=True, defaults=D(r=0.2, space=10)),
    dict(prog='LO-TEK BITS2', name='Lo-Tek Bits II', cat='Kits', fixed='keep', oneshot=True, defaults=D(r=0.2, space=10)),
    dict(prog='SPACE JUNK', name='Space Junk', cat='Kits', fixed='keep', oneshot=True, defaults=D(r=0.3, echo=12, space=20)),
    dict(prog='DRIPPINGS', name='Drippings', cat='Kits', fixed='keep', oneshot=True, defaults=D(r=0.3, echo=14, space=30)),
    dict(zones=bank(['TOMATOSPACE', 'TUBULOID', 'TWINKLECLOCK', 'TWINKLETOES', 'HORNETS', 'TRANSPORT', 'PLANETARY',
                     'RECTIFIER', 'TUNING IN...', 'PERISCOPIC', 'CRYPTIC', 'DATATUBE', 'JET WHINE', 'PRIMAL', 'TRILLINGS',
                     'ARCANE', 'SYNSECTS', 'STAR SPIN', 'BLUR'], loops=False),
         name='Sci-Fi', cat='FX', oneshot=True, defaults=D(r=0.4, echo=14, space=30)),
    dict(zones=bank(['BREAKIN UP', 'CHAOTICA', 'CLEANLINESS', 'DESTUCTO', 'HUSH-HUSH', 'HEROIN WIND', 'IRON LUNG', 'CRACKLER',
                     'ENTANGLED', 'MAYDAY', 'ZIPPIN', 'NEUROSCAN', 'ROLLING HAIR', 'EXCAVATOR', 'CYCLEFOAM', 'INSULATOR 1',
                     'VELVETSCRAPS', 'RADIOBLIPS', 'SONGSCAN', 'CLUTCH'], loops=False),
         name='Chaos + Mutants', cat='FX', oneshot=True, defaults=D(r=0.4, echo=12, space=30)),
    dict(zones=bank(['ATLANTIS', 'ATMOSCHIMES', 'ZENITH ZAP', 'DESCENDER', 'INSANE FLANG', 'NIGHTMARISH', 'GLIDERS',
                     'TIMETRAVELER', 'ACCELERATOR', 'ULTRASWEEP', 'WATER ROARS', 'WHIZZBYS', 'UNISONIC', 'BIGTROUBLE',
                     'CYCLOTRON 1', 'ANTICS', 'SPANNING', 'BIG RIG', 'PLATFORM 1', 'RIP CORD 1', 'RIP KNIFE', 'AIR RELEASE'],
                    loops=False),
         name='Sweepers', cat='FX', oneshot=True, defaults=D(r=0.4, echo=12, space=32)),
    dict(zones=bank(['HEY BUBBA', 'SOMEBODY', 'COMMUNIQUE', 'SPEED FREAK', 'SINGSCAN', 'TUNERVOX', 'OPERAWAVES 1',
                     'OPERAWAVES 2', 'BEE PEOPLE', 'ABDUCTION', 'HEY THERE'], loops=False),
         name='Talkies', cat='FX', oneshot=True, defaults=D(r=0.4, echo=16, space=30)),
]


def tempo_bank(vols, name):
    return dict(zones=lambda src: bank([p for v in vols for p in src.vol_programs(v)], group=1, limit=48)(src),
                name=name, cat='Loops', defaults=D(tone=100, r=0.05, space=6))


patches += [tempo_bank(['01 50-69 BPM', '02 70-79 BPM'], 'Loops 57-79 BPM'),
            tempo_bank(['03 80-89 BPM', '04 90-99 BPM'], 'Loops 80-99 BPM'),
            tempo_bank(['05 100-109', '01 110-119'], 'Loops 100-119 BPM'),
            tempo_bank(['02 120-129', '03 130-139'], 'Loops 120-139 BPM'),
            tempo_bank(['04 140-159', '05 160-480'], 'Loops 140-180 BPM')]

SPEC = dict(
    isos=[os.environ.get('ISO_A', '/root/orbit/src/rare/dr2a.iso'), os.environ.get('ISO_B', '/root/orbit/src/rare/dr2b.iso')],
    name='Darkness and Light', accent='#E8D27A', motif='rings',
    credit='Spectrasonics Distorted Reality 2: Darkness & Light (1997), Akai CD-ROMs (archive.org/details/SPEC-AKAICDS)',
    patches=patches)

if __name__ == '__main__':
    build(SPEC)
