"""Heart of Asia: Spectrasonics Heart of Asia (1997) - played and phrased by master players: Chinese ban-di and qu-di
flutes, guzheng, pipa, luan, Thai khlui and bisua, jakay, sitar (with and without tampura), and libraries of phrases
(Indian piccolo, alto and bass flutes, Balinese seruling and bunga, Chinese temple and bamboo flutes) laid one per key."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from curate import build, D

W = lambda **k: D(tone=k.get('tone', 96), a=k.get('a'), r=k.get('r', 0.6), motion=k.get('motion', 4), echo=k.get('echo', 6),
                  space=k.get('space', 28))
P = lambda **k: D(tone=100, r=k.get('r', 0.9), echo=k.get('echo', 6), space=k.get('space', 26))

PLAYED = [  # (program, name, category, defaults)
    ('BAN-DI -V  A', 'Ban-Di Flute', 'Winds', W(a=0.02, r=0.5)), ('BAN-DI F  A', 'Ban-Di Flutter', 'Winds', W(a=0.02, r=0.5)),
    ('QU-DI -V  A', 'Qu-Di Flute', 'Winds', W(a=0.02, r=0.5)), ('QU-DI F  A', 'Qu-Di Flutter', 'Winds', W(a=0.02, r=0.5)),
    ('BISUA WT  A', 'Bisua Reed', 'Winds', W(a=0.03, r=0.6)), ('KHLUI WT  A', 'Khlui Flute', 'Winds', W(a=0.03, r=0.6)),
    ('GUZHEN A', 'Guzheng', 'Plucked', W(r=1.6, space=22)), ('JAKAY -V A', 'Jakay', 'Plucked', W(r=1.2, space=22)),
    ('JAKAY MF A', 'Jakay Soft', 'Plucked', W(r=1.2, space=22)),
    ('LUAN -V A', 'Luan', 'Plucked', W(r=1.4, space=22)), ('LUAN TREM A', 'Luan Tremolo', 'Plucked', W(r=0.8, space=22)),
    ('PIPA -V A', 'Pipa', 'Plucked', W(r=1.4, space=22)), ('PIPA TRM2B-V', 'Pipa Tremolo', 'Plucked', W(r=0.8, space=22)),
    ('SITAR A', 'Sitar', 'Plucked', W(r=2.0, space=24)), ('SITAR-TAM A', 'Sitar + Tampura', 'Plucked', W(r=2.4, space=24)),
]
PHRASES = [  # one phrase per key, played as recorded
    ('INSTANT ASIA', 'Instant Asia'),
    ('IND PC MENU', 'Indian Piccolo Phrases'), ('IND ALT MENU', 'Indian Alto Flute Phrases'), ('IND BS MENU', 'Indian Bass Flute Phrases'),
    ('SERUL MENU', 'Seruling Phrases'), ('BUNGA MENU', 'Bunga Phrases'),
    ('CHINA MENU 1', 'Bamboo Flute Phrases I'), ('CHINA MENU 2', 'Bamboo Flute Phrases II'), ('CHINA MENU 3', 'Bamboo Flute Phrases III'),
    ('CHINA MENU 4', 'Bamboo Flute Phrases IV'), ('CHINA MENU 5', 'Bamboo Flute Phrases V'), ('CHITMPL MENU', 'Temple Flute Phrases'),
    ('CHINA BIRDS', 'China Birds'), ('CHINA GHOST', 'China Ghost'),
    ('GUZHEN MENU1', 'Guzheng Phrases I'), ('GUZHEN MENU2', 'Guzheng Phrases II'), ('JAKAY MENU', 'Jakay Phrases'),
    ('LUAN CHORDS', 'Luan Chords'), ('PIPA MENU PH', 'Pipa Phrases'), ('GLISS MENU', 'Sitar Glisses'),
    ('SITAR MENU 1', 'Sitar Phrases I'), ('SITAR MENU 2', 'Sitar Phrases II'), ('SITAR MENU 3', 'Sitar Phrases III'),
]
EXTRA = {'Khlui Flute': dict(shift='auto'), 'Jakay': dict(shift=-12), 'Jakay Soft': dict(shift=-12), 'Pipa': dict(shift=-12),
         'Pipa Tremolo': dict(shift=-12), 'Sitar': dict(shift=-12), 'Sitar + Tampura': dict(shift=-12), 'Ban-Di Flute': dict(retune_hi=340), 'Ban-Di Flutter': dict(retune_hi=340)}
patches = [dict(dict(prog=p, name=n, cat=c, defaults=d, octfix=False, shift=0), **EXTRA.get(n, {})) for p, n, c, d in PLAYED]
patches += [dict(prog=p, name=n, cat='Phrases', fixed='keep', defaults=P()) for p, n in PHRASES]

# disc 2: gamelan and the orchestras of Indonesia, Malaysia and Thailand, Chinese and Indian percussion
GAMELAN = [('BNANG WT1A-V', 'Bonang'), ('BONANG TT1-V', 'Bonang Pelog'), ('BNANG WT2A-V', 'Bonang II'), ('GAMBANG-V A', 'Gambang'),
           ('KENONG WTA-V', 'Kenong'), ('KONGWONG-V A', 'Kong Wong Lek'), ('KULTANG WTA', 'Kulintang'),
           ('BSKULNG WT A', 'Bass Kulintang'), ('RNT THUN A-V', 'Ranat Thun'), ('SAR MID -V A', 'Saron'),
           ('SAR LO WTA-V', 'Saron Low'), ('SAR HI WTA-V', 'Saron High'), ('ANGKLUNGS A', 'Angklung'),
           ('KEMPUR WTA-V', 'Kempur Gong'), ('SEWUKAN GONG', 'Sewukan Gong')]
KITS2 = [('INDIAN MENU', 'Indian Percussion'), ('CHINESE MENU', 'Chinese Percussion'), ('GENDANG DRM', 'Gendang Drum'),
         ('HAIRY DRUM', 'Hairy Drum'), ('MALAY PERC', 'Malay Percussion'), ('WAYANG PERC', 'Wayang Kulit Percussion'),
         ('FINGERCYMS-V', 'Finger Cymbals')]
PHRASES2 = [('BONANG MENU', 'Bonang Phrases'), ('GAMBANG MENU', 'Gambang Phrases'), ('KENONG MENU', 'Kenong Phrases'),
            ('KONGWONGMENU', 'Kong Wong Phrases'), ('K.TANG MENU', 'Kulintang Phrases'), ('RANTTHN MENU', 'Ranat Thun Phrases'),
            ('GLN HIT MENU', 'Gamelan Hits'), ('GAMLN MENU 1', 'Gamelan Orchestra I'), ('GAMLN MENU 2', 'Gamelan Orchestra II'),
            ('GAMLN MENU 3', 'Gamelan Orchestra III'), ('MLYORC MENU1', 'Malay Orchestra I'), ('MLYORC MENU2', 'Malay Orchestra II'),
            ('MLY PH MENU3', 'Malay Orchestra III'), ('MLY PH MENU4', 'Malay Orchestra IV'), ('THAIORC MENU', 'Thai Orchestra'),
            ('ANGKLNG MENU', 'Angklung Phrases'), ('CH.LRG MENU', 'Chinese Cymbals Large'), ('CH.SML MENU', 'Chinese Cymbals Small'),
            ('KASI MENU', 'Kasi Cymbals'), ('DRAGON MENU1', 'Dragon Drums I'), ('DRAGON MENU2', 'Dragon Drums II'),
            ('INDIA MENU 1', 'Indian Ensemble I'), ('INDIA MENU 2', 'Indian Ensemble II'), ('INDIA MENU 3', 'Indian Ensemble III'),
            ('INDIA MENU 4', 'Indian Ensemble IV'), ('INDIA MENU 5', 'Indian Ensemble V'), ('INDIA MENU 6', 'Indian Ensemble VI'),
            ('INDSONG MENU', 'Indian Drum Song'), ('MLYDRM MENU1', 'Malay Drums I'), ('MLYDRM MENU2', 'Malay Drums II'),
            ('WYGKLT MENU1', 'Wayang Kulit I'), ('WYGKLT MENU2', 'Wayang Kulit II')]
G = lambda r: D(tone=100, r=r, echo=4, space=26)

ISOS = [p for p in ('/root/orbit/src/spec/asia1.iso', '/root/orbit/src/spec/asia2.iso', '/root/orbit/src/spec/asia3.iso')
        if os.path.exists(p) and os.path.getsize(p) > 600e6]
if any(i.endswith('asia2.iso') for i in ISOS):
    OCT = {'Bass Kulintang': -12, 'Saron': 24, 'Saron Low': 24, 'Saron High': 24}   # measured: whole patch an octave off
    patches += [dict(prog=p, name=n, cat='Gamelan', defaults=G(3.0 if 'Gong' in n else 1.6), octfix=False, shift=OCT.get(n, 0),
                     retune=False, srfix=False, offset_fix=True) for p, n in GAMELAN]
    patches += [dict(prog=p, name=n, cat='Percussion', fixed='keep', oneshot=True, defaults=D(tone=100, r=0.3, space=14))
                for p, n in KITS2]
    patches += [dict(prog=p, name=n, cat='Ensembles' if any(w in n for w in ('Orchestra', 'Ensemble', 'Drum', 'Wayang', 'Cymbal', 'Hits'))
                     else 'Phrases', fixed='keep', defaults=P()) for p, n in PHRASES2]

# disc 3: the erhu, and the voices
VOICES = [('CANTON MENU1', 'Cantonese Diva I'), ('CANTON MENU2', 'Cantonese Diva II'), ('CANTON MENU3', 'Cantonese Diva III'),
          ('THAI F.MENU', 'Thai Diva'), ('ALAAP F.MENU', 'Alaap Female'), ('ALAAP M.MENU', 'Alaap Male'),
          ('HINDI F.MENU', 'Hindi Female'), ('KANADA MENU', 'Kanada Female'), ('SANS F.MENU1', 'Sanskrit Female I'),
          ('SANS F.MENU2', 'Sanskrit Female II'), ('SANS M.MENU', 'Sanskrit Male'), ('INDO MENU 1', 'Indonesian Male I'),
          ('INDO MENU 2', 'Indonesian Male II'), ('MALAY MENU 1', 'Malay Male I'), ('MALAY MENU 2', 'Malay Male II'),
          ('MALAY MENU 3', 'Malay Male III'), ('TBT F.MENU 1', 'Tibetan Girl I'), ('TBT F.MENU 2', 'Tibetan Girl II'),
          ('TIBET M.MENU', 'Tibetan Man'), ('TIBET F.MENU', 'Tibetan Woman'), ('DHARMA MENU', 'Tibetan Dharma'),
          ('WILDTBT MENU', 'Wild Tibet'), ('CHINESE GUY', 'Chinese Man'), ('DAOPOET MENU', 'Dao Poet'),
          ('MALAY FEMALE', 'Malay Woman'), ('MALAY M.MENU', 'Malay Man'), ('INDIGRP MENU', 'Indian Group'),
          ('INDOGRP MENU', 'Indonesian Group')]
if any(i.endswith('asia3.iso') for i in ISOS):
    patches += [dict(prog='ERHU VLN A-V', name='Erhu', cat='Bowed', defaults=W(a=0.04, r=0.7), octfix=False, shift=0)]
    patches += [dict(prog=p, name=n, cat='Bowed', fixed='keep', defaults=P()) for p, n in
                (('ERHU MENU 1', 'Erhu Phrases I'), ('ERHU MENU 2', 'Erhu Phrases II'), ('ERHU FX MENU', 'Erhu FX'),
                 ('WOOLBOW MENU', 'Wool Bow'))]
    patches += [dict(prog=p, name=n, cat='Voices', fixed='keep', defaults=P(space=30)) for p, n in VOICES]
    patches += [dict(prog='ATMOS MENU', name='Asian Atmospheres', cat='Atmospheres', fixed='keep', defaults=P(r=2.0, space=34))]

SPEC = dict(isos=ISOS, name='Heart of Asia', accent='#C8102E', motif='rings', srfix=True, retune=True,
            credit='Spectrasonics Heart of Asia (1997), Akai CD-ROMs (archive.org/details/SPEC-AKAICDS)', patches=patches)

if __name__ == '__main__':
    build(SPEC)
