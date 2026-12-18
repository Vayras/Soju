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
    ('INSTANT ASIA', 'Instant Asia'), ('INDIAN MENU', 'Indian Menu'),
    ('IND PC MENU', 'Indian Piccolo Phrases'), ('IND ALT MENU', 'Indian Alto Flute Phrases'), ('IND BS MENU', 'Indian Bass Flute Phrases'),
    ('SERUL MENU', 'Seruling Phrases'), ('BUNGA MENU', 'Bunga Phrases'),
    ('CHINA MENU 1', 'Bamboo Flute Phrases I'), ('CHINA MENU 2', 'Bamboo Flute Phrases II'), ('CHINA MENU 3', 'Bamboo Flute Phrases III'),
    ('CHINA MENU 4', 'Bamboo Flute Phrases IV'), ('CHINA MENU 5', 'Bamboo Flute Phrases V'), ('CHITMPL MENU', 'Temple Flute Phrases'),
    ('CHINA BIRDS', 'China Birds'), ('CHINA GHOST', 'China Ghost'),
    ('GUZHEN MENU1', 'Guzheng Phrases I'), ('GUZHEN MENU2', 'Guzheng Phrases II'), ('JAKAY MENU', 'Jakay Phrases'),
    ('LUAN CHORDS', 'Luan Chords'), ('PIPA MENU PH', 'Pipa Phrases'), ('GLISS MENU', 'Sitar Glisses'),
    ('SITAR MENU 1', 'Sitar Phrases I'), ('SITAR MENU 2', 'Sitar Phrases II'), ('SITAR MENU 3', 'Sitar Phrases III'),
]
EXTRA = {'Khlui Flute': dict(shift='auto'), 'Ban-Di Flute': dict(retune_hi=340), 'Ban-Di Flutter': dict(retune_hi=340)}
patches = [dict(dict(prog=p, name=n, cat=c, defaults=d, octfix=False, shift=0), **EXTRA.get(n, {})) for p, n, c, d in PLAYED]
patches += [dict(prog=p, name=n, cat='Phrases', fixed='keep', defaults=P()) for p, n in PHRASES]

ISOS = [p for p in ('/root/orbit/src/spec/asia1.iso', '/root/orbit/src/spec/asia2.iso', '/root/orbit/src/spec/asia3.iso')
        if os.path.exists(p) and os.path.getsize(p) > 600e6]
SPEC = dict(isos=ISOS, name='Heart of Asia', accent='#C8102E', motif='rings', srfix=True, retune=True,
            credit='Spectrasonics Heart of Asia (1997), Akai CD-ROMs (archive.org/details/SPEC-AKAICDS)', patches=patches)

if __name__ == '__main__':
    build(SPEC)
