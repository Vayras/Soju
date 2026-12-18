"""Hard + Loud: Universal Sound Bank Soundscan Vol. 1 "Hard & Loud Techno" (Akai S1000 CD, 1998).
Tempo-locked 909 / TB construction sets, kick and hat banks, industrial basses, bells and sci-fi noise."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from curate import build, D, bank

SETS = [('909THUNDE160', 'Thunder 160'), ('MAD909 150', 'Mad 909 150'), ('POWER909 140', 'Power 909 140'),
        ('DROME909 140', 'Drome 909 140'), ('HARDBEAT 135', 'Hardbeat 135'), ('TRASHBEAT180', 'Trashbeat 180'),
        ('FACTORY 152', 'Factory 152'), ('MAD TB 152', 'Mad TB 152'), ('KAOTIK 152', 'Kaotik 152'),
        ('ALIEN 146', 'Alien 146'), ('DROME 146', 'Drome 146'), ('NUCLEAR', 'Nuclear')]

patches = [dict(zones=bank([p], loops=False), name=n, cat='Construction Sets', oneshot=True,
                defaults=D(tone=100, r=0.1, echo=0, space=8)) for p, n in SETS]
patches += [
    # drums
    dict(zones=bank(['HARD BD'], loops=False), name='Hard Kicks', cat='Kits', oneshot=True, defaults=D(r=0.1, space=4)),
    dict(zones=bank(['SD', 'CLAPS+RIM', 'HH', 'PERCS'], loops=False), name='Snares Claps Hats', cat='Kits', oneshot=True,
         defaults=D(r=0.1, space=10)),
    dict(zones=bank(['HARD KIT'], loops=False), name='Hard Kit', cat='Kits', oneshot=True, defaults=D(r=0.1, space=8)),
    dict(zones=bank(['SOFT KIT'], loops=False), name='Soft Kit', cat='Kits', oneshot=True, defaults=D(r=0.1, space=10)),
    dict(zones=bank(['SCENE 1'], loops=False), name='Scene I', cat='Kits', oneshot=True, defaults=D(r=0.1, space=10)),
    dict(zones=bank(['SCENE 2'], loops=False), name='Scene II', cat='Kits', oneshot=True, defaults=D(r=0.1, space=10)),
    # pitched
    dict(prog='SYNTHBASS 1', name='Industrial Bass 1', cat='Basses', autoroot=True, defaults=D(tone=78, r=0.2, space=6)),
    dict(prog='SYNTHBASS 3', name='Industrial Bass 3', cat='Basses', autoroot=True, defaults=D(tone=78, r=0.2, space=6)),
    dict(prog='SYNTHBASS 5', name='Industrial Bass 5', cat='Basses', autoroot=True, defaults=D(tone=78, r=0.2, space=6)),
    dict(prog='SYNTHBASS 7', name='Industrial Bass 7', cat='Basses', autoroot=True, defaults=D(tone=78, r=0.2, space=6)),
    dict(prog='SYNTHBASS 8', name='Industrial Bass 8', cat='Basses', autoroot=True, defaults=D(tone=78, r=0.2, space=6)),
    dict(prog='TRAXBASS', name='Trax Bass', cat='Basses', defaults=D(tone=80, r=0.2, space=6)),
    dict(prog='BELL BASS', name='Bell Bass', cat='Basses', defaults=D(tone=82, r=0.3, echo=10, space=10)),
    dict(prog='STRATOBELLS2', name='Strato Bells', cat='Bells', autoroot=True, defaults=D(tone=86, r=1.0, echo=22, space=30)),
    dict(prog='TRACKBELLS 1', name='Track Bells', cat='Bells', defaults=D(tone=86, r=1.0, echo=22, space=30)),
    dict(prog='LARSENSTACK1', name='Larsen Stack', cat='Synths', defaults=D(tone=80, r=0.6, echo=16, space=26)),
    dict(prog='TRASH WIND 2', name='Trash Wind', cat='Synths', defaults=D(tone=80, r=0.6, echo=16, space=26)),
    dict(prog='EL.SCREAM 2', name='Electric Scream', cat='Leads', defaults=D(tone=76, r=0.5, echo=18, space=24)),
    dict(prog='NOIZFALL', name='Noizfall', cat='FX', defaults=D(tone=84, r=0.8, echo=14, space=28)),
    # noise
    dict(zones=bank(['BIRDY 160', 'MORSE 160', 'STATIC 180', 'CHEMIC 180', 'ASTEROID 180', 'SEQUENCOR'], loops=False),
         name='Signals', cat='FX', oneshot=True, defaults=D(r=0.3, echo=14, space=22)),
    dict(zones=bank(['HALLU', 'CARTOON', 'SONAR', 'OLDRAVE', 'RANDOM', 'GEIGER'], loops=False),
         name='Hallucinations', cat='FX', oneshot=True, defaults=D(r=0.3, echo=14, space=24)),
    dict(zones=bank(['BLURP LOW', 'BLURP HI', 'INTERFERENCE', 'FROGGERS'], loops=False),
         name='Blurps', cat='FX', oneshot=True, defaults=D(r=0.3, echo=10, space=18)),
    dict(zones=bank(['RADIO FX', 'WORKS', 'SAS', 'RUMBLE', 'CARTRASH', 'METAFX'], loops=False),
         name='Machines', cat='FX', oneshot=True, defaults=D(r=0.3, echo=10, space=22)),
    dict(zones=bank(['INSECTUS', 'WAR FX', 'CYBERGUN', 'TELEPORT', 'PACVOX'], loops=False),
         name='War Room', cat='FX', oneshot=True, defaults=D(r=0.3, echo=12, space=26)),
]

SPEC = dict(
    iso=os.environ.get('ISO', '/root/orbit/src/rare/soundscan01.iso'),
    name='Hard and Loud', accent='#FF2E4D', motif='drawbars',
    credit='Universal Sound Bank Soundscan Vol. 1 Hard & Loud Techno, Akai CD (archive.org/details/soundscan-01)',
    patches=patches)

if __name__ == '__main__':
    build(SPEC)
