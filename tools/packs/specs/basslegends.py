"""Bass Legends: Spectrasonics Bass Legends (1997) - Marcus Miller and Abraham Laboriel, sampled in detail
(the 'A' programs: every few notes, round-the-neck), plus their groove loops. Akai CD-ROMs."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from curate import build, D, bank

B = lambda **k: D(tone=k.get('tone', 88), r=k.get('r', 0.25), motion=k.get('motion', 0), echo=k.get('echo', 0), space=k.get('space', 6))
P = [('MM RAGGA A', 'MM Ragga'), ('MM DUB A', 'MM Deep Dub'), ('MM HIP-HOP A', 'MM Hip-Hop'), ('MM ULT.PIK A', 'MM Ultra Pick'),
     ('MM GO-GO A', 'MM Go-Go Mute'), ('MM THUMBS A', 'MM Thumbs'), ('MM SLP POP A', 'MM Slap Pop'), ('MM PWR SLP A', 'MM Power Slap'),
     ('MM ULTX CHRD', 'MM Ultronix Chords'), ('MM FLS HRM A', 'MM Fretless Harmonics'),
     ('MM HOOD A', 'MM Hood Boom'), ('MM JZ.FNGR A', 'MM Jazz Finger'), ('MM WRM FLS A', 'MM Warm Fretless'),
     ('MM BRT FLS A', 'MM Bright Fretless'), ('MM JACO A', 'MM Jaco Fretless'), ('MM JC.OCT. A', 'MM Jaco Octaves'),
     ('AL LATIN 1A', 'Abe Latin'), ('AL P.SOUL A', 'Abe P-Bass Soul'), ('AL P.BS F  A', 'Abe P-Bass Forte'),
     ('AL FRENCH A', 'Abe French Fretless'), ('AL DRK FLS A', 'Abe Dark Fretless'), ('AL HOLLOW A', 'Abe Hollow Fretless'),
     ('AL V.FUNK A', 'Abe Valley Funk'), ('AL V.POPS A', 'Abe Valley Pops'), ('AL 8-STR A', 'Abe 8-String'),
     ('JP FUNK-V3 A', 'John 6-String Funk'), ('JP BALLAD A', 'John 6-String Ballad'), ('JP DEEP6 P A', 'John Deep Six'),
     ('JP 6-STR-V A', 'John Fingered'), ('JP MONDO A', 'John Mondo Fretless'), ('JP FRTLS-6 A', 'John 6-String Fretless'),
     ('JP ROCKER A', 'John Rocker'), ('JP GRUNGE A', 'John Grunge'), ('JP FUZZ A', 'John Fuzz'), ('JP ROCKPIK A', 'John Rock Pick'),
     ('JP R+B MT. A', 'John R+B Muted'), ('JP AC.BSV3 A', 'John Acoustic Upright'), ('JP AC.HARM A', 'John Upright Harmonics')]
GROOVES = [('MM RAGGA', 'Ragga Groove 73'), ('MM JOY DUB', 'Joy Dub Groove 89'), ('MM S.BRONX', 'South Bronx Groove 90'),
           ('MM JACO FUNK', 'Jaco Funk Groove 95'), ('MM DEF MUTE', 'Def Mute Groove 99'), ('MM SW.FUNK', 'Swing Funk Groove 99'),
           ('MM HARD FUNK', 'Hard Funk Groove 102'), ('MM TWEAKY', 'Tweaky Groove 105'), ('MM NASTY', 'Nasty Groove 110'),
           ('MM GROOVER', 'Groover 120'), ('MM BOOGALOO', 'Boogaloo Groove 124'),
           ('JP INNERCITY', 'Inner City Groove 77'), ('JP SHUFFIT.', 'Shuffit Groove 80'), ('JP ACIDSWING', 'Acid Swing Groove 85'),
           ('JP GREASEPIK', 'Grease Pick Groove 85'), ('JP SWAMP FNK', 'Swamp Funk Groove 86'), ('JP LEDHEAD', 'Ledhead Groove 93'),
           ('JP MEAN SW.', 'Mean Swing Groove 99'), ('JP AFRO FUNK', 'Afro Funk Groove 104'), ('JP MR. COOL', 'Mr Cool Groove 110'),
           ('JP BIG THUMB', 'Big Thumb Groove 115'), ('JP STP.CHASE', 'Chase Groove 116'), ('JP THROB', 'Throb Groove 120'),
           ('JP MR.MOTOWN', 'Motown Groove 120'), ('JP KILLER J.', 'Killer J Groove 121'), ('JP SWING CAT', 'Swing Cat Groove 151')]

patches = [dict(prog=p, name=n, cat='Fretless' if any(k in p for k in ('FLS', 'JACO', 'FRENCH', 'HOLLOW', 'JC.OCT', 'MONDO', 'FRTLS'))
                else 'Upright' if 'AC.' in p else 'Basses', defaults=B(space=10 if 'FLS' in p else 6), octfix=False) for p, n in P]
patches += [dict(prog=p, name=n, cat='Bass Grooves', fixed='keep', oneshot=True, defaults=D(tone=100, r=0.1, space=6))
            for p, n in GROOVES]
patches += [dict(zones=bank(['88 SLITHER', '114 SLIPPER', '130 RUN LOOP', '136 HAMMR LP', '175 DUB WALK'], group=1),
                 name='Marcus FX Loops', cat='Bass Grooves', oneshot=True, defaults=D(tone=100, r=0.1, space=8))]

SPEC = dict(isos=['/root/orbit/src/spec/basslegends1.iso', '/root/orbit/src/spec/basslegends2.iso'],
            name='Bass Legends', accent='#FFB347', motif='drawbars',
            credit='Spectrasonics Bass Legends (1997), Marcus Miller, Abraham Laboriel + John Patitucci, Akai CD-ROMs (archive.org/details/SPEC-AKAICDS)',
            patches=patches)

if __name__ == '__main__':
    build(SPEC)
