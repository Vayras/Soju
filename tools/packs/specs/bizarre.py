"""Bizarre Guitar: Spectrasonics Bizarre Guitar (1997), Akai S1000 CD-ROM. Guitars bowed, fed back, processed and
turned into pads, drones, stings, dive-bombs and strange loops."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from curate import build, D, bank


def tex(prog, name, cat='Guitar Pads', **kw):
    d = dict(prog=prog, name=name, cat=cat, octfix=False, shift=0,
             defaults=D(tone=kw.pop('tone', 84), a=kw.pop('a', 0.4), r=kw.pop('r', 3.0), motion=kw.pop('motion', 14),
                        echo=kw.pop('echo', 16), space=kw.pop('space', 48)))
    d.update(kw); return d


PADS = [('BYZANTIUM', 'Byzantium'), ('ORACLE SHEEN', 'Oracle Sheen'), ('KYOTOTREM', 'Kyoto Trem'), ('SHAWSHANK', 'Shawshank'),
        ('RADIODRONES', 'Radio Drones'), ('REGAL', 'Regal'), ('PILGRIMAGE 1', 'Pilgrimage'), ('OBELISK', 'Obelisk'),
        ('GLEAMING MIX', 'Gleaming'), ('ICICLES 1', 'Icicles'), ('ESTUARY 1', 'Estuary'), ('CIRCADIAN', 'Circadian'),
        ('SLEEP CYCLE1', 'Sleep Cycle'), ('HEARTLAND 1', 'Heartland'), ('CASCADING', 'Cascading'), ('YEARNING PAD', 'Yearning'),
        ('VEIL VAPOR', 'Veil Vapor'), ('PAX', 'Pax'), ('TRANSLUCENT', 'Translucent'), ('SHADOWLANDS1', 'Shadowlands'),
        ('GLOW', 'Glow'), ('FJORDS', 'Fjords'), ('NEPAL', 'Nepal'), ('LAMENTATION1', 'Lamentation'), ('ISHMAEL PAD1', 'Ishmael'),
        ('KATMANDU', 'Katmandu'), ('HIMALAYA', 'Himalaya'), ('ARAMAIC PAD1', 'Aramaic'), ('GLASSWELL 1', 'Glasswell'),
        ('NORTH POLE', 'North Pole'), ('HALO 1', 'Halo')]
DARK = [('DECEIVED', 'Deceived'), ('CLOAKING', 'Cloaking'), ('DISFIGURED', 'Disfigured'), ('SHATTER', 'Shatter'),
        ('MERCENARY', 'Mercenary'), ('GORGE', 'Gorge'), ('DESOLATE', 'Desolate'), ('GNAWING', 'Gnawing'), ('HOWLER', 'Howler'),
        ('HUNCHBACK', 'Hunchback'), ('RAVENOUS 1', 'Ravenous'), ('STRUMENDO 1', 'Strumendo'), ('SINISTER', 'Sinister'),
        ('CONTORTION 1', 'Contortion'), ('FORLORN 1', 'Forlorn')]
BOWED = [('BOWED GTR A', 'Bowed Guitar'), ('MAUNU STR 1', 'Maunu Strings'), ('GAMAUNU 1', 'Gamaunu'), ('TEMPLE 1', 'Temple Bells'),
         ('MONASTERY', 'Monastery')]

patches = [tex(p, n) for p, n in PADS]
patches += [tex(p, n, cat='Drones', tone=80, a=1.0, r=4.0, motion=10, space=50) for p, n in DARK]
patches += [tex(p, n, cat='Bowed + Bells', a=0.1, r=2.5, relfix=True) for p, n in BOWED]
patches += [
    dict(zones=bank(['DEVASTATOR', 'TORTURE', 'GRAVITAS', 'OUTBURST', 'DIP DOWN', 'HAZARD', 'SLIDEKICK', 'SHRIEK', 'SCALD',
                     'RUPTURE', 'SECRET CITY', 'SHUDDER', 'SPITTLE', 'SHRAPNEL', 'RIPPED', 'SEVERED'], loops=False),
         name='Shock Stings', cat='Hits', oneshot=True, defaults=D(r=0.5, echo=12, space=34)),
    dict(zones=bank(['CABLE SHAFT', 'LIVE WIRE', 'FLARE', 'SPROCKET', 'SHUT-EYE', 'DISSENSION', 'PINION', 'THREATEN',
                     'EXTERMINATOR', 'BUZZBURST', 'MONEY SPARX', 'CONVEYOR', 'IRRITANT 1', 'IRRITANT 2', 'IRRITANT 3',
                     'SPIT STORM', 'WHITEY', 'RAD DRUG 1'], loops=False),
         name='X-Posers + Feedback', cat='FX', oneshot=True, defaults=D(r=0.4, echo=12, space=28)),
    dict(zones=bank(['PLUMMETING', 'LUNGE', 'ELEVATION', 'LEAP O FAITH', 'FIVE DIVE', 'PIKE', 'PLUNGE', 'HARMFALL 1',
                     'HARMFALL 2', 'HARMFALL 3', 'HARMFALL 4', 'ACENSION 1', 'DECENSION', 'LEECHES 1', 'GUSHERSLIDE',
                     'GUSH CRUSH', 'SPLUTTER', 'KUKLA', 'FRAN', 'OLLIE'], loops=False),
         name='Dive Bombs + Slides', cat='FX', oneshot=True, defaults=D(r=0.4, echo=14, space=28)),
    dict(prog='SPARX   MENU', name='Sparx', cat='Kits', fixed='keep', oneshot=True, defaults=D(r=0.3, echo=12, space=22)),
    dict(prog='SWIPERS MENU', name='Swipers', cat='Kits', fixed='keep', oneshot=True, defaults=D(r=0.3, echo=12, space=22)),
    dict(prog='SLASHER MENU', name='Slashers', cat='Kits', fixed='keep', oneshot=True, defaults=D(r=0.3, echo=10, space=20)),
]


def tempo_bank(vols, name):
    return dict(zones=lambda src: bank([p for v in vols for p in src.vol_programs(v)], group=1, limit=48)(src),
                name=name, cat='Loops', defaults=D(tone=100, r=0.05, space=8))


patches += [tempo_bank(['01 ATONAL LP', '02 MYSTICAL', '04 ARPEGIATE'], 'Atonal + Mystical Loops'),
            tempo_bank(['03 WEIRD WAH', '05 TEKNO GTR'], 'Weird Wah + Tekno Loops'),
            tempo_bank(['06 EDGY LPS1', '01 EDGY LPS2', '02 HEADBANGS'], 'Edgy + Headbang Loops')]

SPEC = dict(iso=os.environ.get('ISO', '/root/orbit/src/rare/bizarre.iso'), name='Bizarre Guitar', accent='#C4FF4D', motif='waves',
            credit='Spectrasonics Bizarre Guitar (1997), Akai CD-ROM (archive.org/details/SPEC-AKAICDS)', patches=patches)

if __name__ == '__main__':
    build(SPEC)
