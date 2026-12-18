"""Vocal Planet: Spectrasonics Vocal Planet (1999), discs 3 (Jazz + FX) and 5 (World Voices). Sung jazz chords and
vocal basses you can play, scat and world-voice phrases laid out one per key, and vocal percussion kits."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from curate import build, D, bank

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

DISCS = [d for d in ('vp3', 'vp5', 'vp1', 'vp2', 'vp4') if os.path.exists(f'/root/orbit/src/spec/{d}.iso')
         and os.path.getsize(f'/root/orbit/src/spec/{d}.iso') >= 681885696]
ISOS = [f'/root/orbit/src/spec/{d}.iso' for d in DISCS]
at = lambda d: DISCS.index(d)


def tempo_bank(progs, bpm, **k):
    f = bank(progs, **k)
    def g(src):
        zs = f(src)
        for z in zs: z.tempo = bpm
        return zs
    return g


PH = lambda **k: D(tone=100, r=k.get('r', 0.4), echo=8, space=k.get('space', 22))
CH = lambda: D(tone=90, a=0.05, r=1.4, motion=6, echo=8, space=36)

if 'vp1' in DISCS:   # Gospel
    i = at('vp1')
    patches += [dict(prog=f'{p}@{i}', name=n, cat='Gospel Choir', octfix=False, shift=0, defaults=CH()) for p, n in (
        ('GOSPEL-V 1A', 'Gospel Vowels'), ('GOSPEL-V 2A', 'Gospel Vowels II'), ('GOSP WHOAS A', 'Gospel Whoas'),
        ('GOSP YEAH  A', 'Gospel Yeahs'), ('GOSP WHOOS A', 'Gospel Whoos'), ('KIDS CHOIR', 'Kids Choir'),
        ('GOSP OOS P A', 'Gospel Oos Soft'), ('GOSP OOS F A', 'Gospel Oos Full'), ('GOSP OHS A', 'Gospel Ohs'),
        ('GOSP HMMS  A', 'Gospel Hmms'), ('MINOR SC. A', 'Minor Scoops'))]
    patches += [dict(prog=f'{p}@{i}', name=n, cat='Gospel Choir', fixed='keep', defaults=CH()) for p, n in (
        ('JESUS CHORDS', 'Jesus Chords'), ('LOVE  CHORDS', 'Love Chords'), ('PEACE CHORDS', 'Peace Chords'),
        ('JOY   CHORDS', 'Joy Chords'))]
    G = lambda ps: [f'{p}@{i}' for p in ps]
    patches += [
        dict(zones=bank(G(['LUVSETMEFREE', 'WHOA OHS', 'FREEDOM', 'GLORY SUNG', 'LAYYOURHANDS', 'NO-NO GUYS', 'OH LORD',
                           'HOLY SPIRIT', 'GRACE+MERCY', 'MY SOUL', 'LOVE JESUS', 'WE ADORE U', 'THANK U JC']), first=36, limit=91),
             name='Gospel Phrases', cat='Gospel Phrases', fixed='keep', oneshot=True, defaults=PH()),
        dict(zones=bank(G(['ALLELUJAHS', 'KING OFKINGS', 'LORD OFLORDS', 'ALLELUS SOFT', 'SPIRIT SONG']), first=36, limit=91),
             name='Hallelujah', cat='Gospel Phrases', fixed='keep', oneshot=True, defaults=PH(space=30)),
        dict(zones=bank(G(['MY SOUL UYC', 'SO AWESOME', 'GIVE PRAISE', 'RAIN ON US', 'KEEPTHEFAITH', 'IWILLPRAISE',
                           'UYC JUNGLE', 'UYC STAMPEDE']), first=36, limit=91),
             name='Youth Choir Phrases', cat='Gospel Phrases', fixed='keep', oneshot=True, defaults=PH()),
        dict(zones=bank(G(['MS OOHS SOLO', 'MS MMMS SOLO', 'MS GOSPEL 1', 'MS GOSPEL 2', 'MS GOSPEL 3', 'MS GOSPEL 4',
                           'EH GOSPEL 1', 'EH GOSPEL 2']), first=36, limit=91),
             name='Gospel Soloists', cat='Gospel Phrases', fixed='keep', oneshot=True, defaults=PH()),
        dict(zones=bank(G(['YELLS+SHOUTS', 'ALLELUSHOUTS', 'VICTORY', 'JESUS SHOUTS', 'HEY SHOUTS', 'GLORY SHOUTS',
                           'UYC SHOUTS', 'UYC HOOTS', 'UYC SCREAMS']), first=36, limit=91),
             name='Church Shouts', cat='Gospel Phrases', fixed='keep', oneshot=True, defaults=PH(r=0.2)),
        dict(zones=bank(G(['JOHN 3-16', 'TRUST LORD', '23RD PSALM', 'PREACHING', 'PREACH-SHOUT']), first=36, limit=91),
             name='Preacher', cat='Gospel Phrases', fixed='keep', oneshot=True, defaults=PH()),
        dict(zones=bank(G(['GOSPEL CLAPS', 'GOSPEL SNAPS', 'UYC CLAPS']), first=36, limit=91),
             name='Claps + Snaps', cat='Vocal Percussion', fixed='keep', oneshot=True, defaults=PH(r=0.1, space=10)),
        dict(zones=bank(G(['WORSHIP AMBI', 'GOING2CHURCH', 'GO 2 CHURCH', 'JUBILATION', 'OUTBURST', 'SML APPLAUSE']), first=48),
             name='Church Ambience', cat='Atmospheres', fixed='keep', defaults=PH(r=1.5, space=20)),
        dict(prog=f'086 CIRCLES@{i}', name='Circles 86', cat='Vocal Loops', fixed='keep', defaults=PH(r=0.1)),
        dict(prog=f'120 CIRCLES@{i}', name='Circles 120', cat='Vocal Loops', fixed='keep', defaults=PH(r=0.1)),
    ]

if 'vp4' in DISCS:   # R&B + Dance
    i = at('vp4')
    G = lambda ps: [f'{p}@{i}' for p in ps]
    for ps, n, bpm in ((['DOO-WOP', 'DAHDAPDADNDA'], 'Doo-Wop 73', 73), (['NA-NA LA-LA'], 'Na-Na La-La 77', 77),
                       (['SHOO-BEE-DOO', 'HO-WHOA', 'DIP-DIP-DOO', 'UHOH-WHOA'], 'Shoo-Bee-Doo 80', 80),
                       (['WHOA-OO-WHOA', 'HMM-MMM'], 'Whoa-Oo 85', 85), (['DAH-DAT-DUH', 'HUH CHORDS', 'UHH CHORDS'], 'Boy Girl 86', 86),
                       (['OH TRAIN CHD', 'DABEDAPEDODA', 'OHH FALL', 'HIYAAH BEND'], 'Soul Group 100', 100),
                       (['LETS DANCE', 'EVERYBODY', 'OO-OO-OO-OOO', 'DANCE-DANCE', 'COME ON', 'WOW LINDA'], 'Dance Group 120', 120)):
        patches.append(dict(zones=tempo_bank(G(ps), bpm, first=36, limit=91), name=n, cat='Vocal Groups', fixed='keep',
                            defaults=PH(r=0.2)))
    patches += [
        dict(zones=bank(G(['AR R+B-W1', 'AR R+B-W2', 'AR SUNG BITS', 'DD R+B', 'KH R+B 1', 'KH R+B 2', 'KH R+B 3', 'KH R+B 4',
                           'EH R+B 2', 'EH R+B 1', 'KO BREATHY', 'KO R+B MOANS', 'KO BABY BITS', 'LT R+B LICKS', 'LT SOULFUL',
                           'LT HUMMING']), first=36, limit=91),
             name='R&B Singers', cat='Phrases', fixed='keep', oneshot=True, defaults=PH()),
        dict(zones=bank(G(['DD FALSETTO', 'TB BITS', 'KH DANCE 1', 'KH DANCE 2', 'KH FUNKY WAH', 'CW DANCE', 'DB DANCE-W',
                           'DB DANCE', 'LT DANCE 1', 'LT DANCE 2', 'NK DANCEBITS', 'NK MELLOW', 'NK STRANGE']), first=36, limit=91),
             name='Dance Divas', cat='Phrases', fixed='keep', oneshot=True, defaults=PH()),
        dict(zones=bank(G(['EH YELLS', 'AR YELLS', 'DD YELLS', 'GRUNTIES', 'ROCK SCREAMS', 'TB GOOFY', 'FEMALE YELLS']), first=36, limit=91),
             name='Yells + Screams', cat='Spoken', fixed='keep', oneshot=True, defaults=PH(r=0.2)),
        dict(zones=bank(G(['KH SHOUTS', 'AR SPOKEN', 'DD SPOKEN', 'DB SPOKEN', 'CW SPOKEN', 'NK SPOKEN', 'LT SPOKEN', 'LM WOW']),
                        first=36, limit=91),
             name='Spoken Words', cat='Spoken', fixed='keep', oneshot=True, defaults=PH(r=0.2)),
        dict(zones=bank(G(['TB BOASTS 1', 'TB BOASTS 2', 'TB YEAHS', 'TB SULTRY', 'ER HIP-HOP 1', 'ER HIP-HOP 2', 'ER HIP-HOP 3',
                           'ER YEAHS']), first=36, limit=91),
             name='Hip-Hop Vocals', cat='Spoken', fixed='keep', oneshot=True, defaults=PH(r=0.2)),
        dict(zones=bank(G(['EH COUNTING', 'ER COUNTING', 'TB COUNTING', 'ACCAPELLA123', 'EH CATCH PH1', 'EH CATCH PH2',
                           'EH CATCH PH3', 'BASS CATCHPH', 'EH MR.LOW']), first=36, limit=91),
             name='Counts + Catchphrases', cat='Spoken', fixed='keep', oneshot=True, defaults=PH(r=0.2)),
        dict(zones=bank(G(['ER SHOUTING', 'ER SPEAKING', 'ER WHISPERS', 'ER GOOFY', 'ROBOCHEESY']), first=36, limit=91),
             name='Sci-Fi Cheese', cat='Spoken', fixed='keep', oneshot=True, defaults=PH(r=0.2)),
    ]

def named_tempo_bank(progs, **k):
    """Loops whose program names start with their tempo ('096 CLAP GRV', '108CLAPFEET1'): each loop carries its own."""
    import re as _re
    def g(src):
        out, seen = [], set()
        for pn in progs:
            m = _re.match(r'\s*(\d{2,3})', pn)
            for z in bank([pn], first=0, loops=True)(src):
                if z.src in seen: continue
                seen.add(z.src)
                if m: z.tempo = int(m.group(1))
                out.append(z)
        out = out[:k.get('limit', 91)]
        for i, z in enumerate(out): z.lo = z.hi = z.root = k.get('first', 36) + i
        return out
    return g


if 'vp2' in DISCS:   # Blues + Soul, claps, stomps and mouth grooves
    i = at('vp2')
    G = lambda ps: [f'{p}@{i}' for p in ps]
    patches += [
        dict(zones=bank(G(['EU BLUES 1', 'EU BLUES 2', 'GUS BLUES 1', 'GUS BLUES 2', 'GUS MOANIN', 'ED BLUES 1', 'ED BLUES 2',
                           'ED BLUES 3', 'ED MOANING', 'ED GROANING', 'ED BITS', 'EL BLUES 1', 'EL BLUES 2', 'EL MEAN BABY',
                           'EL MOANIN']), first=36, limit=91),
             name='Blues Singers', cat='Phrases', fixed='keep', oneshot=True, defaults=PH()),
        dict(zones=bank(G(['EU TALES', 'EU UHH YEAH', 'EU LAUGH', 'ED STORIES', 'ED LAUGHS', 'GUS SPOKEN', 'EL DIALOG', 'EL BITS',
                           'EL LAUGHS']), first=36, limit=91),
             name='Blues Tales', cat='Spoken', fixed='keep', oneshot=True, defaults=PH(r=0.2)),
        dict(zones=bank(G(['EH FREE SOUL', 'EH CROONING', 'AR CROONING', 'AR SOULWORD1', 'AR SOULWORD2', 'AR BITS SOFT', 'CW MELLOW-W1',
                           'CW MELLOW-W2', 'CW LOUD SOUL', 'CW BLUE SOUL', 'CW SOFT SOUL', 'CW BLUESY-W1', 'CW BLUESY-W2']), first=36, limit=91),
             name='Soul Singers', cat='Phrases', fixed='keep', oneshot=True, defaults=PH()),
        dict(zones=bank(G(['EH MMMS SOUL', 'AR MMMS LONG', 'AR MMMS SHRT']), first=36, limit=91),
             name='Soul Hums', cat='Phrases', fixed='keep', oneshot=True, defaults=PH(space=30)),
        dict(zones=bank(G(['ACCAPELLAGRP', 'ACCAPELLA BS', 'ACCAPELLA 1', 'ACCAPELLA 2', 'ACCAPELLA 3', 'ACCAPELLA 4',
                           'ACCAPELLA 5']), first=36, limit=91),
             name='A Cappella Group', cat='Vocal Groups', fixed='keep', oneshot=True, defaults=PH()),
        dict(prog=f'AR PRC LICKS@{i}', name='Mouth Licks', cat='Vocal Percussion', fixed='keep', oneshot=True,
             defaults=PH(r=0.1, space=8)),
    ]
    vols = {v['name'].strip(): [it[1] for it in v['items'] if it[0] == 'p']
            for part in __import__('curate').Source([ISOS[i]]).discs[0].img.parts for v in part['volumes']}
    pick = lambda *names: G([p for n in names for p in vols.get(n, [])])
    patches += [
        dict(zones=named_tempo_bank(pick('1 G.CLAPS 96', '2 G.CLAP 125', '3 TAMBBK 160', '4 CLAP FEET', '5 SLAP STOMP')),
             name='Claps + Stomps', cat='Groove Sets', fixed='keep', defaults=PH(r=0.06, space=10)),
        dict(zones=named_tempo_bank(pick('6 LPS 66-87', '7 LPS 88-96')), name='Mouth Grooves 66-96 BPM', cat='Groove Sets',
             fixed='keep', defaults=PH(r=0.06, space=6)),
        dict(zones=named_tempo_bank(pick('8 LPS 98-113', '9 LP 114-119')), name='Mouth Grooves 98-119 BPM', cat='Groove Sets',
             fixed='keep', defaults=PH(r=0.06, space=6)),
        dict(zones=named_tempo_bank(pick('1 LP 120-234')), name='Mouth Grooves 120-234 BPM', cat='Groove Sets',
             fixed='keep', defaults=PH(r=0.06, space=6)),
    ]

SPEC = dict(isos=ISOS, name='Vocal Planet', accent='#FF8F6B', motif='waves',
            credit='Spectrasonics Vocal Planet (1999), Akai CD-ROMs (archive.org/details/SPEC-AKAICDS)', patches=patches)

if __name__ == '__main__':
    build(SPEC)
