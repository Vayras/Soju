"""Symphony of Voices: Spectrasonics Symphony of Voices (1996) - the London choir (ahs, ohs, oos, mms, swells,
men and women apart), choir chords, Ligeti-style clusters and the choir FX. Akai CD-ROMs."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from curate import build, D, bank

V = lambda **k: D(tone=k.get('tone', 86), a=k.get('a', 0.12), r=k.get('r', 1.8), motion=k.get('motion', 8), echo=k.get('echo', 6), space=k.get('space', 52))
CHOIR = [('LC  AHS-VM A', 'London Choir Ahs'), ('LC OHS1-VM A', 'London Choir Ohs'), ('LC OHS2-VM A', 'London Choir Ohs II'),
         ('LC  OOS-VM A', 'London Choir Oos'), ('LC  MMS    A', 'London Choir Mms'), ('LCF AHS-VM A', 'Women Ahs'),
         ('LCF OHS-V  A', 'Women Ohs'), ('LCF OOS-VM A', 'Women Oos'), ('LCM EES 8  A', 'Men Ees'),
         ('C.SWELL AH A', 'Choir Swell Ah'), ('C.SWELL OH A', 'Choir Swell Oh'), ('C.SWELL MM A', 'Choir Swell Mm'),
         ('SWELL OCT. A', 'Octave Swell'), ('SOP 5THSM AS', 'Soprano Fifths'), ('SOP OHS   AM', 'Soprano Ohs')]
CHORDS = [('MAJOR  -V  A', 'Major Chord Choir'), ('MINOR  -VM A', 'Minor Chord Choir'), ('MAJOR  MM  A', 'Major Mm'),
          ('MINOR  MM  A', 'Minor Mm'), ('SUSPEND P  A', 'Suspended Choir'), ('BIG MAJ-MIN', 'Big Major Minor')]
FX = ['VERTIGO FX', 'FEM SWOOP FX', 'OCTAVE FALLS', 'MURMURINGS 1', 'MURMURINGS 2', 'GUTTERAL 1', 'GUTTERAL 2', 'GUTTER SPIN',
      'WHISPERING 1', 'WHISPERING 2', 'WHISPERING 3', 'CHATTERING 1', 'CHATTERING 2', 'CLUSTERS MEN', 'CLUSTER 1', 'CLUSTER 2',
      'AVANTE GARDE', 'AVANTE G.01', 'AVANTE G.02', 'LIGETI FX', 'LIGETI FX 1', 'LIGETI FX 2', 'LIGETI FX 3',
      'GLIDE CHORD1', 'GLIDE CHORD2', 'SLIDE CHORD1', 'SLIDE CHORD2', 'MISERERE MEI', 'MORTE DABO', 'ESTO FIDELIS', 'WARM-UP MEN']

BOYS = [('BC  AHS-V  A', 'Boys Choir Ahs'), ('BC  EES-V  A', 'Boys Choir Ees'), ('BC  OOS-V  A', 'Boys Choir Oos'),
        ('BC  MMS    A', 'Boys Choir Mms'), ('ONE BOY AH A', 'Solo Boy Ah'), ('ONE BOY OH A', 'Solo Boy Oh'),
        ('AHEHEEOO   A', 'Boys Vowel Morph'), ('OH-EH-AH   A', 'Boys Oh-Eh-Ah'), ('GREG OHS-V A', 'Gregorian Ohs'),
        ('GREG MMS   A', 'Gregorian Mms'), ('GREG 5TH P A', 'Gregorian Fifths')]
CHANTS = [('AGNUS DEI  A', 'Boys Agnus Dei'), ('KYRIE BOYS A', 'Boys Kyrie'), ('AMEN MAJOR', 'Boys Amen Major'),
          ('AMEN MINOR', 'Boys Amen Minor'), ('BOY PHRASES', 'Solo Boy Phrases'), ('AMENS MENU', 'Gregorian Amens'),
          ('AGNUS DEI', 'Gregorian Agnus Dei'), ('GLORIA', 'Gregorian Gloria'), ('HOSANNA', 'Gregorian Hosanna'),
          ('KYRIEELEISON', 'Gregorian Kyrie'), ('SHORT PHRS P', 'Gregorian Short Phrases')]
patches = [dict(prog=p, name=n, cat='Choir', defaults=V(), octfix=False, relfix=True) for p, n in CHOIR]
patches += [dict(prog=p, name=n, cat='Boys + Gregorian', defaults=V(), octfix=False, relfix=True) for p, n in BOYS]
patches += [dict(prog=p, name=n, cat='Chants', defaults=V(r=2.0), octfix=False, shift=0) for p, n in CHANTS]
patches += [dict(prog=p, name=n, cat='Choir Chords', defaults=V(r=2.2), octfix=False, shift=0) for p, n in CHORDS]
patches += [dict(prog='CLUSTER   FX', name='Cluster FX', cat='Choir FX', fixed='keep', oneshot=True, defaults=V(r=1.5, space=56)),
            dict(zones=bank(FX[:16], loops=False), name='Choir FX I', cat='Choir FX', oneshot=True, defaults=V(r=1.5, space=56)),
            dict(zones=bank(FX[16:], loops=False), name='Choir FX II', cat='Choir FX', oneshot=True, defaults=V(r=1.5, space=56))]

ISOS = [p for p in ('/root/orbit/src/spec/sov1.iso', '/root/orbit/src/spec/sov2.iso', '/root/orbit/src/spec/sov3.iso')
        if os.path.exists(p) and os.path.getsize(p) > 250e6]
SPEC = dict(isos=ISOS, name='Symphony of Voices', accent='#F4E3C1', motif='rings',
            credit='Spectrasonics Symphony of Voices (1996), Akai CD-ROMs (archive.org/details/SPEC-AKAICDS)', patches=patches)

if __name__ == '__main__':
    build(SPEC)
