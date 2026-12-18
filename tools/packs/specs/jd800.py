"""JD-800: USB Samploscopie Vol. 1, Roland JD-800 (Akai S1000 CD). The early-90s digital synth's glassy pads,
Fairlight-ish voices, bells, keys and basses. One patch per sound, using the disc's stereo (#S) program."""
import os, re, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from curate import build, D, Source

PICKS = [
    # volume, name, category, defaults
    ('DEADPADER', 'Dead Pader', 'Pads', D(tone=84, a=0.5, r=3.0, motion=18, echo=10, space=48)),
    ('DYINGFAIR', 'Dying Fair', 'Pads', D(tone=84, a=0.5, r=3.0, motion=18, echo=12, space=50)),
    ('FOREST', 'Forest', 'Pads', D(tone=84, a=0.4, r=2.8, motion=16, echo=10, space=48)),
    ('GENTLEPAD', 'Gentle Pad', 'Pads', D(tone=86, a=0.5, r=3.0, motion=20, echo=8, space=50)),
    ('GROENLAND', 'Groenland', 'Pads', D(tone=82, a=0.6, r=3.2, motion=18, echo=10, space=52)),
    ('HORIZON', 'Horizon', 'Pads', D(tone=84, a=0.5, r=3.0, motion=18, echo=10, space=50)),
    ('MASSIVE', 'Massive', 'Pads', D(tone=82, a=0.3, r=2.6, motion=14, echo=10, space=44)),
    ('NORTH PAD', 'North Pad', 'Pads', D(tone=84, a=0.5, r=3.0, motion=18, echo=10, space=50)),
    ('SLOWHOURS', 'Slow Hours', 'Pads', D(tone=82, a=0.8, r=3.5, motion=20, echo=12, space=55)),
    ('SWELLPAD', 'Swell Pad', 'Pads', D(tone=84, a=0.6, r=3.0, motion=18, echo=10, space=50)),
    ('TRISTESSE', 'Tristesse', 'Pads', D(tone=82, a=0.6, r=3.2, motion=20, echo=12, space=52)),
    ('SWEEPHAZE', 'Sweep Haze', 'Pads', D(tone=86, a=0.5, r=3.0, motion=16, echo=14, space=50)),
    ('JX SWEEP', 'JX Sweep', 'Pads', D(tone=86, a=0.4, r=2.8, motion=16, echo=14, space=46)),
    ('GLASS SONG', 'Glass Song', 'Pads', D(tone=88, a=0.3, r=3.0, motion=14, echo=16, space=50)),
    ('PULSENCE', 'Pulsence', 'Pads', D(tone=86, a=0.3, r=2.6, motion=12, echo=18, space=44)),
    ('FAIRLYVOX', 'Fairly Vox', 'Voices', D(tone=86, a=0.2, r=2.4, motion=14, echo=10, space=48)),
    ('FAIRSPACE', 'Fair Space', 'Voices', D(tone=86, a=0.3, r=2.8, motion=16, echo=12, space=52)),
    ('SPACEVOX', 'Space Vox', 'Voices', D(tone=86, a=0.3, r=2.8, motion=16, echo=12, space=52)),
    ('MELLOCHOIR', 'Mello Choir', 'Voices', D(tone=84, a=0.3, r=2.6, motion=12, echo=8, space=50)),
    ('BREATHY', 'Breathy', 'Voices', D(tone=86, a=0.2, r=2.2, motion=12, echo=10, space=46)),
    ('CRYSRHDS', 'Crystal Rhodes', 'Electric Pianos', D(tone=88, r=1.0, motion=22, echo=14, space=32)),
    ('SPEC.RDS', 'Spectral Rhodes', 'Electric Pianos', D(tone=86, r=1.0, motion=20, echo=14, space=32)),
    ('EDEN PNO', 'Eden Piano', 'Keys', D(tone=88, r=1.2, motion=10, echo=10, space=34)),
    ('PAD PIANO', 'Pad Piano', 'Keys', D(tone=86, r=1.6, motion=12, echo=12, space=40)),
    ('STACK PNO', 'Stack Piano', 'Keys', D(tone=88, r=1.0, motion=10, echo=10, space=32)),
    ('PHASECLAV', 'Phase Clav', 'Clavs', D(tone=86, r=0.4, motion=24, echo=12, space=22)),
    ('BELLS', 'JD Bells', 'Bells', D(tone=90, r=2.2, echo=16, space=40)),
    ('AFRIBELLS', 'Afri Bells', 'Bells', D(tone=88, r=2.0, echo=16, space=38)),
    ('CLEARLITE', 'Clear Lite', 'Bells', D(tone=90, r=2.2, echo=18, space=40)),
    ('HARPONIUM', 'Harponium', 'Plucked', D(tone=88, r=1.4, echo=14, space=34)),
    ('MELLOTRON', 'Tron Strings', 'Strings', D(tone=82, a=0.15, r=1.4, motion=10, echo=8, space=40)),
    ('PWM STRING', 'PWM Strings', 'Strings', D(tone=84, a=0.2, r=1.6, motion=16, echo=8, space=42)),
    ('SYMPHONIC', 'Symphonic', 'Strings', D(tone=84, a=0.25, r=1.8, motion=10, echo=8, space=46)),
    ('VANGELA', 'Vangela', 'Brass', D(tone=84, a=0.1, r=1.4, motion=14, echo=14, space=46)),
    ('ROTORORGAN', 'Rotor Organ', 'Organs', D(tone=86, r=0.2, motion=30, space=24)),
    ('NOTREDAME', 'Notre Dame', 'Organs', D(tone=86, r=1.5, space=56)),
    ('MEGA BASS', 'Mega Bass', 'Basses', D(tone=78, r=0.15, space=4)),
    ('TEKNOBASS1', 'Tekno Bass', 'Basses', D(tone=80, r=0.15, space=4)),
    ('PHASEBASS', 'Phase Bass', 'Basses', D(tone=80, r=0.15, motion=10, space=4)),
    ('FRETLESS', 'Fretless', 'Basses', D(tone=80, r=0.3, space=8)),
    ('SYNTHLEAD', 'JD Lead', 'Leads', D(tone=84, r=0.4, echo=20, space=26)),
    ('MOD. LEAD', 'Mod Lead', 'Leads', D(tone=84, r=0.4, echo=20, space=26)),
    ('JD STACKY', 'JD Stacky', 'Synths', D(tone=86, r=0.8, motion=12, echo=14, space=32)),
    ('RAINSYNTH', 'Rain Synth', 'Synths', D(tone=86, r=1.2, motion=14, echo=20, space=38)),
    ('REZINOID', 'Rezinoid', 'Synths', D(tone=82, r=0.6, echo=16, space=26)),
    ('PHASE HARP', 'Phase Harp', 'Plucked', D(tone=86, r=1.2, motion=18, echo=18, space=36)),
    ('VIDEOPLUCK', 'Video Pluck', 'Plucked', D(tone=86, r=0.8, echo=20, space=30)),
    ('WATERMUSE', 'Water Muse', 'Synths', D(tone=86, r=1.6, motion=18, echo=20, space=42)),
    ('PAN POLE', 'Pan Pole', 'Leads', D(tone=86, r=0.8, echo=18, space=34)),
    ('BOTTLEMAN', 'Bottle Man', 'Leads', D(tone=86, r=0.8, echo=18, space=34)),
    ('CRYSLOGS', 'Crystal Logs', 'Mallets', D(tone=88, r=1.2, echo=16, space=32)),
    ('5THETHNIC', 'Fifth Ethnic', 'Synths', D(tone=86, r=1.0, echo=16, space=34)),
]

NOREL = {'NORTH PAD', 'JD STACKY', 'RAINSYNTH', 'CRYSLOGS', 'HARPONIUM', 'FAIRSPACE', 'DEADPADER'}
ISO = os.environ.get('ISO', '/root/orbit/src/rare/jd800.iso')
_src = Source(ISO)


def stereo_prog(vol):
    progs = _src.vol_programs(vol)
    for rx in (r'^[^AB]*\s#S$', r'#S$', r'#P$', r'#M$'):
        for p in progs:
            if re.search(rx, ' '.join(p.split())):
                return p
    return progs[0]


SPEC = dict(
    iso=ISO, name='JD-800', accent='#6FB7FF', motif='keys',
    credit='USB Samploscopie Vol. 1, Roland JD-800, Akai CD (archive.org/details/jd800-akai)',
    patches=[dict(prog=stereo_prog(v), name=n, cat=c, defaults=d, octfix=False, relfix=v not in NOREL) for v, n, c, d in PICKS])

if __name__ == '__main__':
    build(SPEC)
