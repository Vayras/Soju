"""Hans Zimmer Guitars Vol. 1 + 2: Spectrasonics (1997) - Hans Zimmer's guitar collection and players: PRS and Soldano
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

# Vol. 2: fingerstyle and jazz, mandolin, lap slide, baritone, electric sitar; and the world disc
V2 = [('COLLINGS-4 A', 'Collings Fingerstyle', 'Acoustic', G(r=1.0, space=28)), ('COL HARM   A', 'Collings Harmonics', 'Harmonics', G(r=1.5, space=34)),
      ('JAZZ FIN-4 A', 'Jazz Fingers', 'Jazz', G(r=0.8, space=24)), ('JAZZ PIK-4 A', 'Jazz Pick', 'Jazz', G(r=0.7, space=24)),
      ('JAZZ  OCT- A', 'Jazz Octaves', 'Jazz', G(r=0.7, space=24)), ('JAZZ  HARM A', 'Jazz Harmonics', 'Harmonics', G(r=1.4, space=32)),
      ('MANDOLIN-4 A', 'Mandolin', 'Acoustic', G(r=0.8, space=26)), ('MANDO  CHD A', 'Mandolin Chords', 'Chords', G(r=0.8, space=26)),
      ('LAP SLD -4 A', 'Lap Slide', 'Slide', G(r=1.2, echo=14, space=28)), ('LAP LNG SL A', 'Lap Long Slides', 'Slide', G(r=1.2, echo=14, space=30)),
      ('LAP HARM   A', 'Lap Slide Harmonics', 'Harmonics', G(r=1.6, echo=14, space=34)),
      ('BARI AMP-4 A', 'Baritone Amp', 'Baritone', G(r=0.8, echo=12, space=26)), ('HARM AMP   A', 'Baritone Amp Harmonics', 'Harmonics', G(r=1.4, space=32)),
      ('BARI DI -4 A', 'Baritone DI', 'Baritone', G(r=0.8, space=22)), ('HARM DI    A', 'Baritone DI Harmonics', 'Harmonics', G(r=1.4, space=30)),
      ('E.SITAR  -4A', 'Electric Sitar', 'Electric Clean', G(r=1.0, echo=14, space=28)), ('SITARONICS A', 'Sitaronics', 'Harmonics', G(r=1.6, echo=16, space=34)),
      ('OUD -4     A', 'Oud', 'World Strings', G(r=0.9, space=26)), ('SAZ -4     A', 'Saz', 'World Strings', G(r=1.0, space=26)),
      ('CUMBUS -3  A', 'Cumbus', 'World Strings', G(r=0.9, space=26)), ('Y TAMBUR-2 A', 'Yayli Tambur', 'World Strings', G(a=0.03, r=0.9, space=28)),
      ('CHARA FULL A', 'Charango', 'World Strings', G(r=0.8, space=26)), ('CHARAN CHD A', 'Charango Chords', 'Chords', G(r=0.8, space=26)),
      ('CAVAQUIN-4 A', 'Cavaquinho', 'World Strings', G(r=0.7, space=24)), ('CAVA CHORD A', 'Cavaquinho Chords', 'Chords', G(r=0.6, space=24)),
      ('CUATRO 8-4 A', 'Cuatro', 'World Strings', G(r=0.8, space=26)), ('FLAM NYL-4 A', 'Flamenco Nylon', 'Acoustic', G(r=0.9, space=28)),
      ('FLAM STRUM A', 'Flamenco Strums', 'Chords', G(r=0.8, space=28)), ('FLAM TC -  A', 'Flamenco Tremolo Chords', 'Chords', G(r=0.8, space=28)),
      ('RASG FINAL A', 'Rasgueado Finales', 'Chords', G(r=1.0, space=30))]
ISOS = ['/root/orbit/src/spec/hz1.iso'] + [p for p in ('/root/orbit/src/spec/hz2a.iso', '/root/orbit/src/spec/hz2b.iso')
                                           if os.path.exists(p) and os.path.getsize(p) > 629e6]
if len(ISOS) == 3:
    patches += [dict(prog=p, name=n, cat=c, defaults=d, octfix=False, shift=0) for p, n, c, d in V2]
    patches.append(dict(zones=bank(['COLLINGS FX', 'COL STR SLAP', 'COL BODY HIT', 'COL SCRAPES', 'COL SQUEAKS', 'TAPS     AMP',
                                    'FINGERMT AMP', 'SLIDES   AMP', 'SQUEAKS  AMP', 'BARI FX  AMP'], loops=False, limit=91),
                        name='Guitar Body FX', cat='FX', oneshot=True, defaults=G(r=0.6, echo=12, space=26)))

SPEC = dict(isos=ISOS, srfix=True, retune=True,  # many samples here are 48 kHz audio in 44.1 kHz headers
            name='Hans Zimmer Guitars', accent='#D9A066', motif='waves',
            credit='Spectrasonics Hans Zimmer Guitars Vol. 1 + 2 (1997-98), Akai CD-ROMs (archive.org/details/SPEC-AKAICDS)', patches=patches)

if __name__ == '__main__':
    build(SPEC)
