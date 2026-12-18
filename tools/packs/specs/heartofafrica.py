"""Heart of Africa: Spectrasonics Heart of Africa (1998) - a Zulu/Ugandan choir (ahs, las, yas, oos, mms, staccato
calls), reed pipes, clay flutes and horns, harps, mouth bows and berimbaus, a whole family of kalimbas and mbiras,
balafon and marimbas, and the drums: sangba, dun-dun, Burundi drummers, djembe, talking drums, udu, shakers and bells.
Played instruments keep their own tunings (no retuning; only the disc's 48k/44.1k header offset is taken out)."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from curate import build, D, bank

V = lambda **k: D(tone=k.get('tone', 90), a=k.get('a', 0.05), r=k.get('r', 1.0), motion=4, echo=4, space=k.get('space', 34))
M = lambda r=1.2: D(tone=100, r=r, echo=4, space=22)
H = lambda: D(tone=100, r=0.3, space=12)

PLAYED = [  # program, name, category, defaults
    ('AFRO AHS  AS', 'Choir Ahs', 'Choir', V()), ('AFRO LAS  AS', 'Choir Las', 'Choir', V()), ('AFRO YAS  AS', 'Choir Yas', 'Choir', V()),
    ('AFRO OOS  AD', 'Choir Oos', 'Choir', V()), ('AF.MM V2-A E', 'Choir Mms', 'Choir', V()),
    ('STACC OOS -A', 'Staccato Oos', 'Choir', V(a=0.001, r=0.3)), ('OOS-AHOO A E', 'Oos + Ahoos', 'Choir', V(a=0.001, r=0.3)),
    ('STAC MUMS -A', 'Staccato Mums', 'Choir', V(a=0.001, r=0.3)), ('AFR.MALE PAD', 'Male Voice Pad', 'Choir', V(r=1.6)),
    ('AF.PIPE 1 -V', 'Reed Pipe', 'Winds', V(a=0.01, r=0.4, space=24)), ('AF.PIPE 2', 'Reed Pipe II', 'Winds', V(a=0.01, r=0.4, space=24)),
    ('CLAY FLUTE A', 'Clay Flute', 'Winds', V(a=0.02, r=0.6, space=26)), ('MOZAMB.HORN1', 'Mozambique Horn', 'Winds', V(a=0.01, r=0.5)),
    ('E.AF.HARP 1A', 'East African Harp', 'Strings', M(1.8)), ('E.AF.HARP 2A', 'East African Harp II', 'Strings', M(1.8)),
    ('MOUTHBOW 1', 'Mouth Bow', 'Strings', M(0.8)), ('MOUTHBOW 2 E', 'Mouth Bow II', 'Strings', M(0.8)),
    ('BERIMBAU', 'Berimbau', 'Strings', M(1.2)), ('BS BERIMBAU', 'Bass Berimbau', 'Strings', M(1.4)),
    ('GAMBIAN BOX', 'Gambian Box', 'Strings', M(1.0)),
    ('BZ KALIM 1AS', 'Buzz Kalimba', 'Kalimbas', M(1.8)), ('HIBZ KALI AS', 'High Buzz Kalimba', 'Kalimbas', M(1.4)),
    ('BZ KALIM 2A', 'Buzz Kalimba II', 'Kalimbas', M(1.4)), ('HI KALIMB AS', 'Kalimba', 'Kalimbas', M(1.6)),
    ('RATTLE KL -A', 'Rattle Kalimba', 'Kalimbas', M(1.8)), ('VIB.KALIM A', 'Vibrato Kalimba', 'Kalimbas', M(1.6)),
    ('BS MBIRA 1A', 'Bass Mbira', 'Kalimbas', M(1.4)), ('BS MBIRA 2A', 'Bass Mbira II', 'Kalimbas', M(1.2)),
    ('BUSH.MBIRA A', 'Bush Mbira', 'Kalimbas', M(1.8)), ('GRAND MBIR A', 'Grand Mbira', 'Kalimbas', M(1.8)),
    ('THUMB PIANO', 'Thumb Piano', 'Kalimbas', M(0.8)), ('GOURD SANSA', 'Gourd Sansa', 'Kalimbas', M(1.2)),
    ('METAL SANSA', 'Metal Sansa', 'Kalimbas', M(1.0)),
    ('AMB.BALAFON', 'Balafon', 'Mallets', M(1.0)), ('AF.MARIMBA A', 'African Marimba', 'Mallets', M(1.2)),
    ('SM.MARIMBA A', 'Small Marimba', 'Mallets', M(1.0)), ('BENT MARIMBA', 'Bent Marimba', 'Mallets', M(0.8)),
    ('AFR.XYLO 1', 'African Xylophone', 'Mallets', M(0.9)), ('BUZZ XYLO A', 'Buzz Xylophone', 'Mallets', M(0.8)),
    ('SLIT DRM1 -A', 'Slit Drum', 'Mallets', M(0.9)), ('SLIT DRM2 -A', 'Slit Drum II', 'Mallets', M(0.9)),
    ('TANZNIABELL1', 'Tanzania Bells', 'Mallets', M(3.0)),
]
MENUS = [  # played as recorded, one per key: (program, name, category, one-shot)
    ('CHOIR SHOUTS', 'Choir Shouts', 'Voices', True), ('M CHOIRNOISE', 'Choir Noises', 'Voices', True),
    ('AF.CHANTMENU', 'Chants', 'Voices', False), ('M.CHANT MENU', 'Men Chanting', 'Voices', False),
    ('MALE NOISES', 'Male Calls', 'Voices', True), ('ZULU SAMURAI', 'Zulu Warriors', 'Voices', True),
    ('BERBER YELLS', 'Berber Yells', 'Voices', False), ('FEMALE RAVES', 'Women Calls', 'Voices', True),
    ('ULULATING', 'Ululating', 'Voices', False), ('CH. WHISPERS', 'Choir Whispers', 'Voices', False),
    ('HUNT PIPE TT', 'Hunting Pipes', 'Winds', True), ('MOZ.HRN MENU', 'Mozambique Horn Calls', 'Winds', False),
    ('CONCH MENU', 'Conch Shells', 'Winds', False), ('KUDU FX MENU', 'Kudu Horn FX', 'Winds', False),
    ('CLAY FLT FX', 'Clay Flute FX', 'Winds', False), ('AMB.HRN MENU', 'Horn Atmospheres', 'Winds', False),
    ('ALL BERIMBAU', 'Berimbau Hits', 'Strings', True),
    ('SANGBA MENU', 'Sangba Drums', 'Drums', True), ('DEEP DUN-DUN', 'Dun-Dun', 'Drums', True),
    ('AFR. HYBRIDS', 'Hybrid Drums', 'Drums', True), ('BURUNDI AMB', 'Burundi Drummers', 'Drums', True),
    ('BURUNDI DRY', 'Burundi Dry', 'Drums', True), ('BUILD-UPS', 'Drum Build-Ups', 'Drums', True),
    ('DJEMBE LPS', 'Djembe', 'Drums', True), ('BEKISERABA', 'Ugandan Drums', 'Drums', True),
    ('AMB.TAR HITS', 'Tar Frame Drum', 'Drums', True), ('HAIRCUT DRUM', 'Kenyan Drum', 'Drums', True),
    ('N.AFR.DUMBEK', 'Dumbek', 'Drums', True), ('TALKDRM MENU', 'Talking Drum', 'Drums', True),
    ('TALK BAMBOO', 'Talking Bamboo', 'Drums', True), ('NIGERIAN UDU', 'Udu', 'Drums', True),
    ('KIM-KIM MENU', 'Kim-Kim', 'Drums', True), ('AFRO WOOD', 'African Wood', 'Drums', True),
    ('SLIT HITS ST', 'Slit Hits', 'Drums', True), ('AFRO MENU 1', 'Afro Kit I', 'Drums', True),
    ('AFRO MENU 2', 'Afro Kit II', 'Drums', True), ('AFRO MENU 3', 'Afro Kit III', 'Drums', True),
    ('AFRO MENU 4', 'Afro Kit IV', 'Drums', True),
    ('AFR.SHAKERS', 'Shakers', 'Shakers + Bells', True), ('GOURD RATTLE', 'Gourd Rattles', 'Shakers + Bells', True),
    ('AFR.SHEKERES', 'Shekeres', 'Shakers + Bells', True), ('ANKLEBRACLET', 'Ankle Bracelets', 'Shakers + Bells', True),
    ('DANCIN BELLS', 'Dancing Bells', 'Shakers + Bells', True), ('GOURD GUIRO', 'Gourd Guiro', 'Shakers + Bells', True),
]
OCT = {'Reed Pipe': 12, 'Reed Pipe II': 12, 'Clay Flute': 12, 'East African Harp': -12, 'East African Harp II': -12}  # measured
patches = [dict(prog=p, name=n, cat=c, defaults=d, octfix=False, shift=OCT.get(n, 0), offset_fix=True) for p, n, c, d in PLAYED]
patches += [dict(prog=p, name=n, cat=c, fixed='keep', oneshot=o, defaults=H() if o else V(r=1.2)) for p, n, c, o in MENUS]

# disc 1B: voices, phrases, grooves and songs (each patch is the disc's own menu: one phrase per key, hold to play)
B = [('UM MAY-O', 'Um May-O', 'Choir Phrases'), ('O-WA', 'O-Wa', 'Choir Phrases'), ('MMM+RESPONSE', 'Men Hums', 'Choir Phrases'),
     ('M.MMM CHORDS', 'Men Mmm Chords', 'Choir Phrases'), ('ASUMEBELE', 'Asumebele', 'Choir Phrases'),
     ('M.CHOIR PHRS', 'Men Choir Phrases', 'Choir Phrases'), ('ZULU FEMALES', 'Zulu Women', 'Choir Phrases'),
     ('MIXED CHOIR', 'Mixed Choir', 'Choir Phrases'), ('CLAPIN BERBR', 'Clapping Choir', 'Choir Phrases'),
     ('M.WORDLESS', 'Solo Man', 'Solo Voices'), ('SNEAKY MAN', 'Night Singer', 'Solo Voices'), ('SOLO M.CALLS', 'Man Calls', 'Solo Voices'),
     ('FEMALE CALLS', 'Woman Calls', 'Solo Voices'), ('LULLABYE', 'Lullaby', 'Solo Voices'), ('LITTLE GIRL', 'Little Girl', 'Solo Voices'),
     ('PENNY WH.PHR', 'Pennywhistle', 'Phrases'), ('S.AF.FLT PHR', 'South African Flute', 'Phrases'),
     ('W.AF.SAX PHR', 'West African Sax', 'Phrases'), ('HARP PH MENU', 'Harp Grooves', 'Phrases'),
     ('BERIMB. MENU', 'Berimbau Grooves', 'Phrases'), ('SM MOBOW PHR', 'Mouth Bow Phrases', 'Phrases'),
     ('OUD+DUMBEK', 'Oud + Dumbek', 'Phrases'), ('SINTIR GRVS', 'Sintir', 'Phrases'), ('KWELA GTMENU', 'Kwela Guitar', 'Phrases'),
     ('BZ KALIM2 PH', 'Kalimba Phrases', 'Phrases'), ('VIB KALIM PH', 'Vibrato Kalimba Phrases', 'Phrases'),
     ('BS MBIRA1 PH', 'Mbira Phrases', 'Phrases'), ('GR MBIRA PHR', 'Grand Mbira Phrases', 'Phrases'),
     ('BZXYLO PH MN', 'Xylophone Phrases', 'Phrases'), ('SLIT PH MENU', 'Slit Drum Phrases', 'Phrases'),
     ('BENT PH MENU', 'Bent Marimba Phrases', 'Phrases'),
     ('AFRO TRANCE', 'Afro Trance', 'Grooves'), ('DJEMBE DANCE', 'Djembe Dance', 'Grooves'), ('TRIBAL DANCE', 'Tribal Dance', 'Grooves'),
     ('RAINDANCE', 'Rain Dance', 'Grooves'), ('REJOICING', 'Rejoicing', 'Grooves'), ('HARVEST MENU', 'Harvest', 'Grooves'),
     ('RITUAL DANCE', 'Ritual Dance', 'Grooves'),
     ('MADZI KUZIMA', 'Madzi Kuzima', 'Songs'), ('ISAIA F', 'Isaia', 'Songs'), ('AHO', 'Aho', 'Songs'),
     ('HE IS COMING', 'He Is Coming', 'Songs'), ('SACRED DANCE', 'Sacred Dance', 'Songs'), ('ALLELU-TRIA', 'Alleluia', 'Songs'),
     ('ALLELU-CHANT', 'Alleluia Chant', 'Songs')]

ISOS = [p for p in ('/root/orbit/src/spec/africa1a.iso', '/root/orbit/src/spec/africa1b.iso', '/root/orbit/src/spec/africa2.iso')
        if os.path.exists(p) and os.path.getsize(p) > 628e6]
if any(i.endswith('africa1b.iso') for i in ISOS):
    di = [i for i in ISOS].index([i for i in ISOS if i.endswith('africa1b.iso')][0])
    patches += [dict(prog=f'{p}@{di}', name=n, cat=c, fixed='keep', defaults=V(a=0.001, r=0.8, space=24)) for p, n, c in B]
    patches.append(dict(zones=bank([f'{p}@{di}' for p in ('DANCEBRACELT', 'DANCINGMETAL', 'UDU RIM GRV', 'UDU RATTLER', 'UDU CALLS',
                                                       'THICK SHAKES', '3-4 SHAKER', 'AF.SHAKEITUP', 'SYNCOPATE', 'STRAIGHTIME',
                                                       'ZULUS 1 LP', 'ZULUS 2 LP', 'ZULUS 3 LP')], first=36),
                        name='Percussion Loops', cat='Grooves', defaults=V(a=0.001, r=0.3, space=14)))

# Vol. 2: songs recorded in Kenya (each menu: the song's sections one per key), wildlife and village atmospheres, hits
SONGS2 = [('MAASSAI MENU', 'Maasai'), ('GOLI MENU', 'Goli Ni'), ('WOKAN MENU', 'Wokanekwa'), ('TRUKANA MENU', 'Turkana'),
          ('RAINMKR MENU', 'Rainmaker'), ('KAMBA MENU', 'Kamba Dance'), ('NYATITI MENU', 'Nyatiti Harvest'),
          ('SINARAH MENU', 'Sinarah'), ('NANDI MENU', 'Nandi'), ('MAGHEDA MENU', 'Magheda'), ('KAANDA MENU', 'Kaanda'),
          ('DENGHE MENU', 'Denghe'), ('DAGHE  MENU', 'Daghe'), ('FOLK MENU', 'Folk Songs'), ('CATTLE MENU', 'Cattle Song'),
          ('MOGOLYO MENU', 'Mogolyo'), ('FLOWER MENU', 'Blossom'), ('BIRARIO MENU', 'Birario'), ('ANEJIBI MENU', 'Anejibi'),
          ('ISIKUTI MENU', 'Isikuti'), ('NYANZA MENU', 'Nyanza'), ('ACHIBURUMENU', 'Achiburu'), ('WARRIOR MENU', 'Warriors')]
WILD = ['RHINO', 'HIPPO POOL', 'WILDEBEEST', 'MONKEYS 1', 'MONKEYS 2', 'MONKEYS 3', 'MARA CRICKET', 'NIGHT CRICK1', 'NIGHT CRICK2',
        'PLAINS CRICK', 'TINKLE FROGS', 'FLIES', 'FLY-BY', 'MARA BIRDS', 'REED WARBLER', 'WEAVERBIRDS1', 'WEAVERBIRDS2']
VILLAGE = ['RAINSTORM', 'BROOK', 'CHILDS PLAY', 'BREAKFAST', 'MARKETPLACE']
if any(i.endswith('africa2.iso') for i in ISOS):
    d2 = [i.endswith('africa2.iso') for i in ISOS].index(True)
    patches += [dict(prog=f'{p}@{d2}', name=n, cat='Kenya Songs', fixed='keep', defaults=V(a=0.001, r=0.8, space=20)) for p, n in SONGS2]
    patches += [dict(zones=bank([f'{p}@{d2}' for p in WILD], first=48), name='Wildlife', cat='Atmospheres',
                     defaults=V(a=0.2, r=2.0, space=20)),
                dict(zones=bank([f'{p}@{d2}' for p in VILLAGE], first=48), name='Village + Weather', cat='Atmospheres',
                     defaults=V(a=0.2, r=2.0, space=10)),
                dict(prog=f'HITS MENU@{d2}', name='African Hits', cat='Voices', fixed='keep', oneshot=True, defaults=H())]

SPEC = dict(isos=ISOS, name='Heart of Africa', accent='#D9822B', motif='rings',
            credit='Spectrasonics Heart of Africa (1998), Akai CD-ROMs (archive.org/details/SPEC-AKAICDS)', patches=patches)

if __name__ == '__main__':
    build(SPEC)
