"""Hans Zimmer Guitars Vol. 1: Spectrasonics (1997) - Hans Zimmer's guitar collection and players: PRS and Soldano
leads and power chords, Les Paul, Strats, Martin and Guild acoustics, nylon, harmonics, funk chops. Akai CD-ROM."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from curate import build, D, bank

G = lambda **k: D(tone=k.get('tone', 90), a=k.get('a', 0.0), r=k.get('r', 0.6), motion=k.get('motion', 0), echo=k.get('echo', 10), space=k.get('space', 22))
P = [('PRS LEAD   A', 'PRS Lead', 'Electric Leads', G(echo=18, space=26)), ('PRS PINCH A', 'PRS Pinch Harmonics', 'Electric Leads', G(echo=18)),
     ('L.PAUL LD  A', 'Les Paul Lead', 'Electric Leads', G(echo=18, space=26)), ('SOLDANO 12 A', 'Soldano Rock', 'Electric Leads', G(echo=14)),
     ('PRS FEEDBK A', 'PRS Feedback', 'Electric Leads', G(r=1.2, echo=20, space=30)),
     ('POWR CUTS  A', 'PRS Power Cuts', 'Power Chords', G(r=0.3)), ('PRS PC    AS', 'PRS Power Chords', 'Power Chords', G(r=0.5)),
     ('PRS PC SL AS', 'PRS Power Chord Slides', 'Power Chords', G(r=0.5)),
     ('TAKA FNGR-AS', 'Taka Fingerstyle', 'Electric Clean', G(motion=10, space=26)), ('TAKA FUNK  A', 'Taka Funk', 'Electric Clean', G(r=0.3)),
     ('JC-STRT MF A', 'JC Strat', 'Electric Clean', G(motion=8)), ('JC SHEEN  AS', 'JC Strat Sheen', 'Electric Clean', G(motion=16, echo=16, space=30)),
     ('JC MUTED   A', 'JC Strat Muted', 'Electric Clean', G(r=0.25)), ('JC-STRAT POP', 'JC Strat Pop', 'Electric Clean', G(r=0.3)),
     ('FUNK STRAT', 'Funk Strat', 'Electric Clean', G(r=0.3)), ('HYPSTRT MF A', 'Hyped Strat', 'Electric Clean', G(motion=10)),
     ('COMP-SLD   A', 'Compressed Strat Slides', 'Electric Clean', G()), ('TREMO-LUX  A', 'Tremolo Luxury', 'Electric Clean', G(motion=12, space=30)),
     ('JC-HARMONICS', 'JC Harmonics', 'Harmonics', G(r=1.5, echo=14, space=34)), ('TAPONICS   A', 'Taponics', 'Harmonics', G(r=1.2, echo=14, space=34)),
     ('HYPONICS', 'Hyponics', 'Harmonics', G(r=1.4, echo=14, space=34)),
     ('MARTIN 6   A', 'Martin Acoustic', 'Acoustic', G(r=1.0, space=28)), ('MARTIN HMR A', 'Martin Hammer-Ons', 'Acoustic', G(r=0.8)),
     ('GUILD 12  AS', 'Guild 12-String', 'Acoustic', G(r=1.2, motion=8, space=30)), ('HANS NYLON A', 'Hans Nylon', 'Acoustic', G(r=1.0, space=28)),
     ('HAMMER NYL A', 'Nylon Hammer-Ons', 'Acoustic', G(r=0.8)), ('NYLONCHORD A', 'Nylon Chords', 'Acoustic', G(r=1.0, space=30)),
     ('FUNK CHRDS A', 'Funk Chords', 'Chords', G(r=0.3))]

patches = [dict(prog=p, name=n, cat=c, defaults=d, octfix=False, shift=0) for p, n, c, d in P]
patches += [dict(prog='CHUKA MENU', name='Funk Chops', cat='Chops', fixed='keep', oneshot=True, defaults=G(r=0.2)),
            dict(zones=bank(['PRS SLIDES', '747 LANDING', 'JET LAND 1', 'JET LAND 2', 'TAKA SLIDES', 'TAKA SCRAPES', 'JC-SCRAPES'], loops=False),
                 name='Slides + Scrapes', cat='FX', oneshot=True, defaults=G(r=0.6, echo=16, space=30))]

SPEC = dict(iso='/root/orbit/src/spec/hz1.iso', srfix=True, retune=True,  # many samples here are 48 kHz audio in 44.1 kHz headers
            name='Hans Zimmer Guitars', accent='#D9A066', motif='waves',
            credit='Spectrasonics Hans Zimmer Guitars Vol. 1 (1997), Akai CD-ROM (archive.org/details/SPEC-AKAICDS)', patches=patches)

if __name__ == '__main__':
    build(SPEC)
