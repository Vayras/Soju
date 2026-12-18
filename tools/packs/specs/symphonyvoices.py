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
# disc 4: Pop Stacks - multitracked pop voices, men + women and women alone, moving vowels and vowel washes
POP = [('M+F  AHS   A', 'Pop Stack Ahs'), ('M+F  EES   A', 'Pop Stack Ees'), ('M+F  OOS   A', 'Pop Stack Oos'),
       ('M+F  OHS   A', 'Pop Stack Ohs'), ('M+F  MMS   A', 'Pop Stack Mms'), ('M+F  VVS   A', 'Pop Stack Vvs'),
       ('M+F  ZZS   A', 'Pop Stack Zzs'), ('MOVING V.1 A', 'Moving Vowels I'), ('MOVING V.2 A', 'Moving Vowels II'),
       ('MOVING V.3 A', 'Moving Vowels III'), ('MOVING V.4 A', 'Moving Vowels IV'), ('VOWELWASH1 A', 'Vowel Wash I'),
       ('VOWELWASH2 A', 'Vowel Wash II'), ('FEM1 AHS1  A', 'Pop Girls Ahs'), ('FEM2 AHS1  A', 'Pop Girls Ahs II'),
       ('FEM1 OOS1  A', 'Pop Girls Oos'), ('FEM2 OOS1  A', 'Pop Girls Oos II'), ('FEM1 OHS1  A', 'Pop Girls Ohs'),
       ('FEM2 OHS1  A', 'Pop Girls Ohs II'), ('FEM1 MMS1  A', 'Pop Girls Mms'), ('FEM2 MMS1  A', 'Pop Girls Mms II'),
       ('FEM.1 EHS  A', 'Pop Girls Ehs'), ('FEM.1 EES  A', 'Pop Girls Ees'), ('FEM.2 EES  A', 'Pop Girls Ees II')]
S4 = '/root/orbit/src/spec/sov4.iso'
if os.path.exists(S4) and os.path.getsize(S4) >= 677253120:
    ISOS.append(S4)
    patches += [dict(prog=f'{p}@{len(ISOS) - 1}', name=n, cat='Pop Stacks', defaults=V(a=0.08, r=1.6, space=44), octfix=False, shift=0,
                     offset_fix=True)
                for p, n in POP]
SPEC = dict(isos=ISOS, name='Symphony of Voices', accent='#F4E3C1', motif='rings',
            credit='Spectrasonics Symphony of Voices (1996), Akai CD-ROMs (archive.org/details/SPEC-AKAICDS)', patches=patches)



# disc 5: Additional Voices - solo soprano and tenor, whistling, more chant, male pop stacks
S5 = '/root/orbit/src/spec/sov5.iso'
if os.path.exists(S5) and os.path.getsize(S5) >= 580306944:
    ISOS.append(S5); d5 = len(ISOS) - 1
    SPEC['isos'] = ISOS
    patches += [dict(prog=f'{p}@{d5}', name=n, cat=c, defaults=d, octfix=False, shift=0) for p, n, c, d in (
        ('VIBRATO-V  A', 'Soprano Vibrato', 'Soloists', V(a=0.08, r=1.4, space=44)),
        ('VIB LIGHT  A', 'Soprano Light Vibrato', 'Soloists', V(a=0.08, r=1.4, space=44)),
        ('STACCATO-V A', 'Soprano Staccato', 'Soloists', V(a=0.001, r=0.5, space=40)),
        ('OCT VOWELS A', 'Octave Vowels', 'Soloists', V(r=1.6, space=44)),
        ('WHISTLING', 'Whistling', 'Soloists', V(a=0.02, r=0.8, space=34)),
        ('MALE AHS   A', 'Male Stack Ahs', 'Pop Stacks', V(a=0.08, r=1.6, space=44)),
        ('MALE OOS   A', 'Male Stack Oos', 'Pop Stacks', V(a=0.08, r=1.6, space=44)),
        ('MALE OHS   A', 'Male Stack Ohs', 'Pop Stacks', V(a=0.08, r=1.6, space=44)),
        ('MALE MMS   A', 'Male Stack Mms', 'Pop Stacks', V(a=0.08, r=1.6, space=44)),
        ('BGV  OOS 1 A', 'Backing Vocal Oos', 'Pop Stacks', V(a=0.06, r=1.4, space=40)),
        ('BGV  OOS 2 A', 'Backing Vocal Oos II', 'Pop Stacks', V(a=0.06, r=1.4, space=40)))]
    PH5 = lambda: V(a=0.001, r=1.2, space=40)
    patches += [dict(prog=f'{p}@{d5}', name=n, cat='Soloist Phrases', fixed='keep', oneshot=True, defaults=PH5()) for p, n in (
        ('LAMENTING', 'Soprano Lamenting'), ('OPERATIC', 'Soprano Operatic'), ('SERENE MENU', 'Soprano Serene'),
        ('ETHEREAL', 'Soprano Ethereal'), ('LITE LEGATO', 'Soprano Legato'), ('LITE STAC.', 'Soprano Light Staccato'),
        ('LYRICAL MENU', 'Tenor Lyrical'), ('TRIUMPHANT', 'Tenor Triumphant'), ('FALSETTO', 'Tenor Falsetto'),
        ('OPERA LAUGHS', 'Opera Laughs'))]

    def named(prefix, n=24):
        def f(src):
            names = [f'{prefix}{i:02d}@{d5}' for i in range(1, n + 1)]
            return bank([x for x in names if x.split('@')[0] in src.index], first=36, loops=False)(src)
        return f
    patches += [dict(zones=named('SOP TRAD '), name='Soprano Traditional', cat='Soloist Phrases', fixed='keep', oneshot=True, defaults=PH5()),
                dict(zones=named('TENOR TRAD'), name='Tenor Traditional', cat='Soloist Phrases', fixed='keep', oneshot=True, defaults=PH5())]
    patches += [dict(zones=bank([f'{p}@{d5}' for p in ps], first=36, loops=False), name=n, cat='Chants', fixed='keep', oneshot=True,
                     defaults=V(r=2.0)) for ps, n in (
        (['PANGE LINGUA', 'PANGE VERSE1', 'PANGE VERSE2', 'PANGE VERSE3'], 'Pange Lingua'),
        (['GREEK ALLELU', 'GREEK DRONE', 'GREEK SOLO', 'GREEK PIECES'], 'Greek Alleluia'),
        (['VENI  CREATO', 'VENI  VERSE1', 'VENI  VERSE2', 'VENI  VERSE3', 'VENI  AMEN'], 'Veni Creator'))]

if __name__ == '__main__':
    build(SPEC)
