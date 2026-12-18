"""Junglist: drum & bass / jungle pack from Ueberschall Drum'N'Bass Resonance (Akai S1000 CD, 1998).
Breaks you can hold and loop, a chopped break, kits, reese and sub basses, stabs, pads and the odd bits in between."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from curate import build, D, bank

K160 = ['06', '08', '09', '13', '15', '17', '21', '23', '28', '33', '34', '35', '36', '37', '41', '44', '45', '46', '47', '50', '53', '54', '55', '56', '57', '58', '59']
K170 = ['05', '16', '02', '04', '12', '18', '20', '25', '38', '40', '11', '49', '52']
K170_BPM = {'05': 168, '16': 168, '11': 175, '49': 175, '52': 175}
K140 = ['14', '19', '22', '31', '48', '24', '42']
K140_BPM = {'24': 145, '42': 145}


def dr(k, bpm): return f'{k} DR  {bpm}'


SPEC = dict(
    iso=os.environ.get('ISO', '/root/orbit/src/rare/dnb-resonance.iso'),
    name='Junglist', accent='#B8F23A', motif='rings',
    credit="Ueberschall Drum'N'Bass Resonance, Akai CD (archive.org/details/ueberschall-drum-n-bass-resonance)",
    patches=[
        # ---- breaks: hold a key to loop the bar, a new key cuts the last one
        dict(zones=bank([dr(k, 160) for k in K160], per=2, limit=48, group=1), name='Breaks 160', cat='Breaks',
             defaults=D(tone=100, r=0.05, space=6)),
        dict(zones=bank([dr(k, K170_BPM.get(k, 170)) for k in K170], per=3, limit=40, group=1), name='Breaks 170', cat='Breaks',
             defaults=D(tone=100, r=0.05, space=6)),
        dict(zones=bank([dr(k, K140_BPM.get(k, 140)) for k in K140], per=4, limit=28, group=1), name='Breaks 140', cat='Breaks',
             defaults=D(tone=100, r=0.05, space=8)),
        dict(zones=bank(['62 DR  160'], group=1, loops=False), name='Chop Shop', cat='Chops', oneshot=True,
             defaults=D(tone=100, r=0.05, space=6)),
        # ---- kits (one-shots on the GM-ish layout the disc uses)
        dict(zones=bank(['04 DR+PERC', '08 DR+PERC'], loops=False), name='Kit Breakbeat', cat='Kits', oneshot=True, defaults=D(r=0.1, space=8)),
        dict(zones=bank(['13 DR+PERC', '17 DR+PERC'], loops=False), name='Kit Darkside', cat='Kits', oneshot=True, defaults=D(r=0.1, space=10)),
        dict(zones=bank(['20 DR+PERC', '23 DR  160'], loops=False, per=12), name='Kit Rollers', cat='Kits', oneshot=True, defaults=D(r=0.1, space=8)),
        dict(zones=bank(['33 DR+PERC', '38 DR+PERC'], loops=False), name='Kit Tech-Step', cat='Kits', oneshot=True, defaults=D(r=0.1, space=8)),
        dict(zones=bank(['44 DR+PERC', '50 DR+PERC', '54 DR+PERC'], loops=False), name='Kit Liquid', cat='Kits', oneshot=True, defaults=D(r=0.1, space=12)),
        dict(zones=bank(['63 DR+PERC'], loops=False), name='Kit Jazz', cat='Kits', oneshot=True, defaults=D(r=0.1, space=14)),
        # ---- basses
        dict(prog='13 BASS', name='Deep Sub', cat='Basses', autoroot=True, defaults=D(tone=60, r=0.12, space=0)),
        dict(prog='38 BASS A', name='Rolling Sub', cat='Basses', autoroot=True, defaults=D(tone=70, r=0.12, space=0)),
        dict(prog='57 BASS B', name='Pressure Sub', cat='Basses', autoroot=True, defaults=D(tone=62, r=0.15, space=0)),
        dict(prog='44 BASS A', name='Bottom End', cat='Basses', autoroot=True, defaults=D(tone=66, r=0.12, space=0)),
        dict(prog='09 BASS A', name='Sub 909', cat='Basses', autoroot=True, defaults=D(tone=70, r=0.12, space=0)),
        dict(prog='06 BASS', name='Wobble Reese', cat='Basses', autoroot=True, defaults=D(tone=80, r=0.2, motion=10, space=4)),
        dict(prog='17 BASS B', name='Reese', cat='Basses', autoroot=True, defaults=D(tone=78, r=0.2, motion=14, space=4)),
        dict(prog='21 BASS A  1', name='Darkside Reese', cat='Basses', autoroot=True, defaults=D(tone=74, r=0.2, motion=12, space=4)),
        dict(prog='53 BASS', name='Growl', cat='Basses', autoroot=True, defaults=D(tone=76, r=0.2, space=4)),
        dict(prog='50 BASS', name='Grit Bass', cat='Basses', autoroot=True, defaults=D(tone=80, r=0.15, space=4)),
        dict(prog='08 BASS', name='Rubber Bass', cat='Basses', autoroot=True, defaults=D(tone=84, r=0.15, space=4)),
        dict(prog='51 BASS', name='Warm Bass', cat='Basses', autoroot=True, defaults=D(tone=80, r=0.2, space=4)),
        dict(prog='34 BASS', name='Round Bass', cat='Basses', autoroot=True, defaults=D(tone=80, r=0.2, space=4)),
        dict(prog='14 BASS C', name='Hollow Bass', cat='Basses', autoroot=True, defaults=D(tone=82, r=0.2, space=6)),
        # ---- stabs + chords
        dict(zones=bank(['05 CHORDS', '07CHORD150', '14CHORD140', '27 CHORDS', '31 CHORDS', '15 CHORD', '17 CHORD160',
                         '21 CHORDS', '24 CHORDS', '35 CHORDS', '38 CHORDS', '48 CHORDS'], loops=False),
             name='Stab Bank', cat='Stabs', oneshot=True, defaults=D(r=0.3, echo=16, space=24)),
        dict(zones=bank(['36 CHORDS', '46 CHORDS', '60 CHORDS', '06 CHORD', '44 CHORD', '52 CHORD'], loops=False),
             name='Stab Bank II', cat='Stabs', oneshot=True, defaults=D(r=0.3, echo=16, space=24)),
        dict(prog='26 CHORD', name='Minor Stab', cat='Stabs', root=60, defaults=D(tone=86, r=0.4, echo=20, space=26)),
        dict(prog='34 CHORD', name='Dream Stab', cat='Stabs', root=48, tune=0.3, defaults=D(tone=84, r=0.5, echo=22, space=30)),
        dict(prog='50 CHORD', name='Glass Stab', cat='Stabs', root=69, tune=0.1, defaults=D(tone=86, r=0.5, echo=20, space=30)),
        # ---- pads + atmospheres
        dict(prog='03 PAD', name='Dark Pad', cat='Pads', root=62, defaults=D(tone=72, a=0.4, r=2.5, motion=20, space=44)),
        dict(prog='08 PAD B', name='Deep Pad', cat='Pads', autoroot=True, defaults=D(tone=70, a=0.5, r=2.8, motion=18, space=46)),
        dict(prog='08 PAD A', name='Air Pad', cat='Pads', autoroot=True, defaults=D(tone=82, a=0.6, r=3.0, motion=24, space=50)),
        dict(prog='13 PAD', name='Mist Pad', cat='Pads', root=60, defaults=D(tone=78, a=0.5, r=2.8, motion=20, space=48)),
        dict(prog='45 PAD B', name='Liquid Pad', cat='Pads', autoroot=True, defaults=D(tone=80, a=0.4, r=2.6, motion=22, space=46)),
        dict(prog='34 PAD', name='Silk Pad', cat='Pads', autoroot=True, defaults=D(tone=80, a=0.4, r=2.6, motion=20, space=46)),
        dict(prog='19 PAD B', name='Night Pad', cat='Pads', autoroot=True, defaults=D(tone=76, a=0.5, r=3.0, motion=26, space=52)),
        dict(prog='14 PAD', name='Hope Pad', cat='Pads', root=65, defaults=D(tone=80, a=0.5, r=2.8, motion=18, space=48)),
        dict(prog='13 ATMO', name='Atmos 13', cat='Atmospheres', defaults=D(tone=80, a=0.8, r=3.5, echo=14, space=55)),
        dict(prog='41 ATMO', name='Atmos 41', cat='Atmospheres', defaults=D(tone=80, a=0.8, r=3.5, echo=14, space=55)),
        dict(prog='56 ATMO', name='Atmos 56', cat='Atmospheres', defaults=D(tone=80, a=0.8, r=3.5, echo=14, space=55)),
        dict(prog='45 VINYL', name='Vinyl Air', cat='Atmospheres', fixed=True, defaults=D(tone=90, r=1.0, space=10)),
        # ---- keys, organs, flutes, synths
        dict(prog='04 ORGAN', name='Rave Organ', cat='Organs', autoroot=True, defaults=D(tone=86, r=0.2, echo=12, space=22)),
        dict(prog='43 ORGAN B', name='Deep Organ', cat='Organs', autoroot=True, defaults=D(tone=80, r=0.2, echo=10, space=24)),
        dict(prog='23 C ORGAN', name='Chord Organ', cat='Organs', autoroot=True, defaults=D(tone=84, r=0.3, echo=14, space=24)),
        dict(prog='08 KEYS', name='Jazz Keys', cat='Keys', autoroot=True, defaults=D(tone=82, r=0.6, motion=18, echo=12, space=30)),
        dict(prog='09 KEYS', name='Soft Keys', cat='Keys', autoroot=True, defaults=D(tone=84, r=0.6, motion=20, echo=12, space=30)),
        dict(prog='47 FLUTE', name='Flute', cat='Leads', autoroot=True, defaults=D(tone=88, r=0.5, echo=22, space=36)),
        dict(prog='46 FLUTE', name='Breathy Flute', cat='Leads', autoroot=True, defaults=D(tone=86, r=0.5, echo=22, space=38)),
        dict(prog='09 SYNTH B', name='Long Synth', cat='Synths', autoroot=True, defaults=D(tone=80, r=1.0, motion=16, echo=16, space=34)),
        dict(prog='20 SYNTH B', name='Soft Synth', cat='Synths', autoroot=True, defaults=D(tone=80, r=0.9, motion=14, echo=16, space=32)),
        dict(prog='33 SYNTH', name='Bright Synth', cat='Synths', autoroot=True, defaults=D(tone=72, r=0.8, echo=18, space=30)),
        dict(prog='49 SYNTH A', name='Warm Synth', cat='Synths', root=48, defaults=D(tone=84, r=0.8, motion=12, echo=16, space=30)),
        dict(prog='57 SYNTH C', name='Shimmer', cat='Synths', autoroot=True, defaults=D(tone=80, r=1.2, motion=16, echo=24, space=40)),
        dict(prog='37 VOX', name='Vox', cat='Voices', autoroot=True, defaults=D(tone=84, a=0.05, r=0.8, echo=22, space=36)),
        dict(prog='49 SYN VOX', name='Synth Vox', cat='Voices', autoroot=True, defaults=D(tone=84, a=0.05, r=0.8, echo=18, space=34)),
        # ---- banks of one-shots
        dict(zones=bank(['32 VOX', '35 VOX', '36 VOX', '43 VOX', '48 VOX', '54 VOX', '23 RADIO', '23RADIO160'], loops=False),
             name='Vox + Radio', cat='FX', oneshot=True, defaults=D(r=0.3, echo=20, space=26)),
        dict(zones=bank(['03 HIT', '08 HIT', '13 HIT', '33 HIT', '61 HIT', '15 TONE', '17 TONE', '44 TONE', '26 TONE'], loops=False),
             name='Hits', cat='Hits', oneshot=True, defaults=D(r=0.3, echo=14, space=22)),
        dict(zones=bank(['02 SFX 170', '06 SFX', '09 SFX', '10 SFX', '13 SFX', '17 SFX', '18 SFX', '20 SFX', '23 SFX', '24 SFX',
                         '25 SFX', '26 SFX', '29 SFX', '34 SFX', '36 SFX', '37 SFX', '45 SFX', '47 SFX', '50 SFX', '52 SFX',
                         '53 SFX', '54 SFX'], loops=False, limit=60),
             name='Jungle FX', cat='FX', oneshot=True, defaults=D(r=0.4, echo=14, space=28)),
    ])

if __name__ == '__main__':
    build(SPEC)
