"""Heart of Africa: Spectrasonics Heart of Africa (1998) - a Zulu/Ugandan choir (ahs, las, yas, oos, mms, staccato
calls), reed pipes, clay flutes and horns, harps, mouth bows and berimbaus, a whole family of kalimbas and mbiras,
balafon and marimbas, and the drums: sangba, dun-dun, Burundi drummers, djembe, talking drums, udu, shakers and bells.
Played instruments keep their own tunings (no retuning; only the disc's 48k/44.1k header offset is taken out)."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from curate import build, D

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

ISOS = [p for p in ('/root/orbit/src/spec/africa1a.iso', '/root/orbit/src/spec/africa1b.iso', '/root/orbit/src/spec/africa2.iso')
        if os.path.exists(p) and os.path.getsize(p) > 628e6]
SPEC = dict(isos=ISOS, name='Heart of Africa', accent='#D9822B', motif='rings',
            credit='Spectrasonics Heart of Africa (1998), Akai CD-ROMs (archive.org/details/SPEC-AKAICDS)', patches=patches)

if __name__ == '__main__':
    build(SPEC)
