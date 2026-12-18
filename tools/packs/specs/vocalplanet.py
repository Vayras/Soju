"""Vocal Planet: Spectrasonics Vocal Planet (1999), discs 3 (Jazz + FX) and 5 (World Voices). Sung jazz chords and
vocal basses you can play, scat and world-voice phrases laid out one per key, and vocal percussion kits."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from curate import build, D

PITCHED = [('OOH MAJOR 9', 'Ooh Major 9', 'Vocal Chords'), ('OOH MINOR 9', 'Ooh Minor 9', 'Vocal Chords'),
           ('OOH SUS 13', 'Ooh Sus 13', 'Vocal Chords'), ('OOH SHARP 9', 'Ooh Sharp 9', 'Vocal Chords'),
           ('OOO MAJOR 7', 'Ooo Major 7', 'Vocal Chords'), ('OOO SUS 13', 'Ooo Sus 13', 'Vocal Chords'),
           ('DAH MINOR 7', 'Dah Minor 7', 'Vocal Chords'), ('DAH 13THS', 'Dah 13ths', 'Vocal Chords'),
           ('COMBO 1 DOOS', 'Jazz Combo Doos', 'Vocal Section'), ('COMBO 2 DAHS', 'Jazz Combo Dahs', 'Vocal Section'),
           ('DOOS MIXED A', 'Mixed Doos', 'Vocal Section'), ('WALKINGDUM-A', 'Walking Dum Bass', 'Vocal Bass'),
           ('THUMS', 'Thum Bass', 'Vocal Bass'), ('LG.DUMMS -AS', 'Dumm Bass', 'Vocal Bass'),
           ('TUVAN DRONES', 'Tuvan Drones', 'World Voices')]
PHRASES = [('HUMAN TRUMPT', 'Human Trumpet'), ('AR JAZZ-SCAT', 'Scat AR'), ('CW JAZZ-SCAT', 'Scat CW'), ('EH JAZZ-SCAT', 'Scat EH'),
           ('LT JAZZ-SCAT', 'Scat LT'), ('JW SCAT 1', 'Scat JW'), ('SA FALSETTO', 'Falsetto'), ('CHEESEY SCAT', 'Cheesy Scat'),
           ('TUVAN LOW 1', 'Tuvan Low'), ('TUVAN HI', 'Tuvan High'), ('LAKOTA 1', 'Lakota'), ('LAKOTAPOWWOW', 'Lakota Powwow'),
           ('HILDEGAARD', 'Hildegaard'), ('QAWALLI', 'Qawwali'), ('E.INDIAN 1', 'East Indian'), ('BULGARIAN', 'Bulgarian'),
           ('BALKAN', 'Balkan'), ('LC CELTIC', 'Celtic'), ('GAELIC M.1', 'Gaelic Men'), ('LG GAELIC 1', 'Gaelic Women'),
           ('WELSH FEM.1', 'Welsh'), ('SAHARAN', 'Saharan'), ('PERSIAN 1', 'Persian'), ('HIMALAYAN', 'Himalayan'),
           ('CARIBBEAN', 'Caribbean'), ('REGGAE', 'Reggae Toasts'), ('BRAZILIAN', 'Brazilian'), ('EASTERN FX', 'Eastern FX'),
           ('SCANDINAVIAN', 'Scandinavian'), ('SERBIAN', 'Serbian'), ('BLACK SEA', 'Black Sea'), ('ANDES SPOKEN', 'Andes')]
KITS = [('AR PERC 1', 'Mouth Kit AR'), ('ER PERC 1', 'Mouth Kit ER'), ('JW PERC 1', 'Mouth Kit JW'), ('AC PERC 1', 'Mouth Kit AC')]

patches = [dict(prog=p, name=n, cat=c, octfix=False, shift=0,
                defaults=D(tone=88, a=0.05, r=1.4, motion=8, echo=10, space=40 if 'Chord' in c else 24)) for p, n, c in PITCHED]
patches += [dict(prog=p, name=n, cat='Phrases', fixed='keep', oneshot=True, defaults=D(tone=100, r=0.3, echo=8, space=22))
            for p, n in PHRASES]
patches += [dict(prog=p, name=n, cat='Vocal Percussion', fixed='keep', oneshot=True, defaults=D(tone=100, r=0.1, space=8))
            for p, n in KITS]

SPEC = dict(isos=['/root/orbit/src/spec/vp3.iso', '/root/orbit/src/spec/vp5.iso'], name='Vocal Planet', accent='#FF8F6B',
            motif='waves', credit='Spectrasonics Vocal Planet (1999), discs 3 + 5, Akai CD-ROMs (archive.org/details/SPEC-AKAICDS)',
            patches=patches)

if __name__ == '__main__':
    build(SPEC)
