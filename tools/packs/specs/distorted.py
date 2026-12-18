"""Distorted Reality: Spectrasonics Distorted Reality (Eric Persing, 1995), Akai S1000 CD-ROM.
Atmospheres, drones, fuzz, rave stabs, cyber toys and the beat loops, picked from the 540 programs on the disc."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from curate import build, D, bank


def pad(prog, name, **kw):
    d = dict(prog=prog, name=name, cat='Atmospheres', octfix=False, shift=0,
             defaults=D(tone=kw.pop('tone', 84), a=kw.pop('a', 0.5), r=kw.pop('r', 3.0), motion=kw.pop('motion', 14),
                        echo=kw.pop('echo', 14), space=kw.pop('space', 48)))
    d.update(kw); return d


def drone(prog, name, **kw):
    d = pad(prog, name, a=1.2, r=4.0, motion=10, echo=10, space=50, **kw); d['cat'] = 'Drones'; return d


SPEC = dict(
    iso=os.environ.get('ISO', '/root/orbit/src/rare/dr1.iso'),
    name='Distorted Reality', accent='#9B6BFF', motif='rings',
    credit='Spectrasonics Distorted Reality (1995), Akai CD-ROM (archive.org/details/SPEC-AKAICDS)',
    patches=[
        # ---- atmospheres
        pad('MEGAPAD AS', 'Megapad', shift='auto', octfix=True),
        pad('ETHEREAL  AS', 'Ethereal', shift='auto', octfix=True, r=5.0),
        pad('SOLIA LONG', 'Solia'),
        pad('GLISSOLIA', 'Glissolia'),
        pad('TRANSOLIA', 'Transolia'),
        pad('FROST', 'Frost', space=56),
        pad('CRYSTALWAVES', 'Crystal Waves', tone=78),
        pad('LIGHT SHAFTS', 'Light Shafts', tone=80),
        pad('ANGEL DUST', 'Angel Dust', tone=80),
        pad('STAR SHOWER', 'Star Shower', tone=82),
        pad('CLOUD BURST', 'Cloud Burst', tone=80),
        pad('EFFERVESCENT', 'Effervescent'),
        pad('PERMUTATIONS', 'Permutations'),
        pad('ICELAND 3', 'Iceland'),
        pad('LOST HORIZON', 'Lost Horizon'),
        pad('DELUSIONS', 'Delusions'),
        pad('SWEEPY WASH', 'Sweepy Wash'),
        pad('TREMOWASH', 'Tremowash'),
        pad('ENIGMATIC', 'Enigmatic'),
        pad('CREEPY', 'Creepy', tone=76),
        pad('SNOWFLAKES', 'Snowflakes', tone=74),
        pad('HARMONIUS', 'Harmonious', shift='auto', octfix=True),
        # ---- drones
        drone('CYBERFAT', 'Cyberfat'),
        drone('CYCLODRONE', 'Cyclodrone'),
        drone('GHANDI DRONE', 'Tanpura Drone'),
        drone('JAKE DRONE', 'Jake Drone'),
        drone('FOGGY BOTTOM', 'Foggy Bottom'),
        drone('GRIND PIPES', 'Grind Pipes'),
        drone('AMBIENT PULS', 'Ambient Pulse'),
        drone('BOTTOMLESS', 'Bottomless'),
        drone('DEPTH PROBE', 'Depth Probe'),
        drone('SUSP.BUILD', 'Suspense Build'),
        drone('HUGE LOCUSTS', 'Huge Locusts'),
        drone('RUMBLER', 'Rumbler'),
        # ---- fuzz, acid + bass
        dict(prog='MORPHUZZ  AS', name='Morphuzz', cat='Basses', defaults=D(tone=78, r=0.6, motion=6, echo=8, space=16)),
        dict(prog='FUZZ REZ FAT', name='Fuzz Rez', cat='Leads', defaults=D(tone=76, r=0.4, echo=16, space=20)),
        dict(prog='TB SUPERFUZZ', name='303 Superfuzz', cat='Basses', autoroot=True, defaults=D(tone=80, r=0.2, echo=12, space=10)),
        dict(prog='TB FAT FUZZ', name='303 Fat Fuzz', cat='Basses', autoroot=True, defaults=D(tone=80, r=0.2, echo=12, space=10)),
        dict(prog='TB CRUSHER', name='303 Crusher', cat='Basses', autoroot=True, defaults=D(tone=76, r=0.2, echo=10, space=10)),
        dict(prog='TB WET FUZZ', name='303 Wet Fuzz', cat='Basses', autoroot=True, defaults=D(tone=80, r=0.2, echo=14, space=12)),
        dict(prog='TUFF GUY', name='Tuff Guy', cat='Basses', autoroot=True, defaults=D(tone=74, r=0.3, space=8)),
        dict(prog='MEGA-CORE', name='Mega-Core', cat='Basses', autoroot=True, defaults=D(tone=74, r=0.3, space=8)),
        dict(prog='BEEF STEW BS', name='Beef Stew', cat='Basses', autoroot=True, defaults=D(tone=74, r=0.3, space=8)),
        dict(prog='RING BASS', name='Ring Bass', cat='Basses', autoroot=True, defaults=D(tone=78, r=0.3, space=10)),
        dict(prog='TUVAN FUZZ 1', name='Tuvan Fuzz', cat='Leads', octfix=False, shift=0, defaults=D(tone=80, r=0.6, echo=18, space=26)),
        dict(prog='TUVAN PULSER', name='Tuvan Pulser', cat='Sequences', autoroot=True, defaults=D(tone=82, r=0.4, echo=14, space=22)),
        # ---- bells, mallets, keys, voices
        dict(prog='STEEL SPIRES', name='Steel Spires', cat='Bells', autoroot=True, defaults=D(tone=86, r=2.4, echo=16, space=40)),
        dict(prog='RUBBER WALLS', name='Rubber Walls', cat='Mallets', autoroot=True, defaults=D(tone=84, r=1.6, echo=12, space=34)),
        dict(prog='SHAKEY JAKE1', name='Shakey Jake', cat='Mallets', defaults=D(tone=84, r=1.6, echo=14, space=34)),
        dict(prog='PIANO WIRE', name='Piano Wire', cat='Keys', octfix=False, shift=0, defaults=D(tone=80, r=2.0, echo=14, space=36)),
        dict(prog='BAD GUY', name='Bad Guy Piano', cat='Keys', octfix=False, shift=0, defaults=D(tone=80, r=2.0, echo=10, space=36)),
        dict(prog='TAJ MAHAL 1', name='Taj Mahal', cat='Bells', octfix=False, shift=0, defaults=D(tone=84, r=2.0, echo=16, space=40)),
        dict(prog='GRACE CHOIR', name='Grace Choir', cat='Voices', autoroot=True, defaults=D(tone=84, a=0.3, r=2.5, echo=10, space=50)),
        dict(prog='REQUIEM', name='Requiem', cat='Voices', octfix=False, shift=0, defaults=D(tone=84, a=0.3, r=2.5, echo=10, space=52)),
        dict(prog='SANCTUS', name='Sanctus', cat='Voices', octfix=False, shift=0, defaults=D(tone=84, a=0.3, r=2.5, echo=10, space=52)),
        dict(prog='CRYING OUT', name='Crying Out', cat='Voices', octfix=False, shift=0, defaults=D(tone=82, a=0.2, r=2.5, echo=18, space=50)),
        # ---- hits + stings (one per key, at their recorded pitch)
        dict(zones=bank(['SCI-FI STING', 'BIG STINGER', 'POWER FINALE', 'PIT HIT 1', 'PIT HIT 2', 'PIT HIT 3', 'MOTHRA SLAM',
                         'PHLANGE HIT1', 'PHLANGE HIT2', 'HIDEOUS HIT', 'HYDRA BLAST', 'BYRD STRIKE', 'GLASS ATTACK',
                         'HOTHEAD 1', 'CLUSTER SLAM', 'TRUCK CHORD'], loops=False),
             name='Stingers', cat='Hits', oneshot=True, defaults=D(r=0.5, echo=12, space=34)),
        dict(zones=bank(['RAVE STOPPER', 'LOFI BEAUTY', 'MONOPOLY BIP', 'RAVIN  MAD', 'HEIDI CHORD', 'JUNGLE CHORD',
                         'MONOPOLY GLD', 'LOONEY BIRD', 'THIN CORE', 'TUFF MINI', 'HOLLORAVER', 'ZAPAMENTO', 'CHEEP SQUARE'], loops=False),
             name='Rave Hits', cat='Stabs', oneshot=True, defaults=D(r=0.3, echo=18, space=24)),
        # ---- fx banks
        dict(zones=bank(['CYBER DOOR 1', 'CYBER DOOR 2', 'CYBER DOOR 3', 'CYBER ALARM1', 'CYBER LIFT', 'CYBER TOY 1',
                         'CYBER TOY 2', 'CYBER TOY 3', 'CYBORG BUG', 'CYBERMONSTER', 'CYBERCRUISER', 'CYBERSWITCH',
                         'CYBORG FROG', 'BABY BORG', 'REACTOR CORE', 'MAN MACHINE'], loops=False),
             name='Cyber Toys', cat='FX', oneshot=True, defaults=D(r=0.3, echo=12, space=20)),
        dict(zones=bank(['MARTIANBOING', 'BUBBLEZ HI', 'BUBBLEZ LOW', 'LIL CHIRPY', 'LIL BIRDY', 'JETSON CAR', 'GLASS UZI',
                         'TOY GUN ROLL', 'SCRAMBLERIZE', 'RACE-O-RAMA', 'KITTY FLUFF', 'SHARDS', 'SPOOKS', 'VANISH',
                         'SUPER NOVA', 'GLASS EYED'], loops=False),
             name='Cartoon Lab', cat='FX', oneshot=True, defaults=D(r=0.3, echo=14, space=24)),
        dict(zones=bank(['FLY-BY 1', 'FLY-BY 2', 'FLY-BY 3', 'FLY-BY 4', 'DOPPLEWHIZ', 'INTERFERENCE', 'HYPER WARP',
                         'LOSING U', 'STATIC', 'NEON HUM', 'BUZZ HUM', 'FAILING BULB', 'TCASHE HUM', 'FLUORESCBUZ2',
                         'PHONE FREQS', 'AIR RAID', 'KLAATU', 'GEIGER', 'TURNTABLES', 'REWIND-FF', 'PHASE STOP'], loops=False),
             name='Fly-Bys + Hum', cat='FX', oneshot=True, defaults=D(r=0.3, echo=10, space=22)),
        # ---- drum kits (the disc's own layouts)
        dict(prog='SUPER 909', name='Super 909', cat='Kits', fixed='keep', oneshot=True, defaults=D(r=0.2, space=8)),
        dict(prog='PHUZZ DRUMZ', name='Phuzz Drums', cat='Kits', fixed='keep', oneshot=True, defaults=D(r=0.2, space=8)),
        dict(prog='TRASH ROCKER', name='Trash Rocker', cat='Kits', fixed='keep', oneshot=True, defaults=D(r=0.2, space=8)),
        dict(prog='RAVELAND RYE', name='Raveland', cat='Kits', fixed='keep', oneshot=True, defaults=D(r=0.2, space=8)),
        dict(prog='SPACEY DRUMS', name='Spacey Drums', cat='Kits', fixed='keep', oneshot=True, defaults=D(r=0.4, echo=12, space=30)),
        dict(prog='AMB.DRM MENU', name='Ambient Drums', cat='Kits', fixed='keep', oneshot=True, defaults=D(r=0.6, space=36)),
        dict(prog='INDUSTRIALS', name='Industrials', cat='Kits', oneshot=True, shift=0, octfix=False, defaults=D(r=0.3, space=16)),
        # ---- beat loops: hold to loop, one at a time
        dict(zones=bank(['INSOMNIAC', 'HYPHOID BTS', 'BIG BONE', 'TRIP-HOPPIN', 'RING-HOPPER', 'DEM BONES', 'MOUTHWASH 1',
                         'MOUTHWASH 2', '7-8 CHUGGIE', 'CHUG SWEEPER', 'BONHAM BURN', 'PIGHEADED', 'WHITE TRASH',
                         'FUNK ON FIRE', 'FUNK FIRE 2', 'PHUZZ PHUNK', 'HARD CORE 1', 'HARD CORE 2', 'HARD CORE 3'], group=1),
             name='Beats 60-110', cat='Breaks', defaults=D(r=0.05, space=6)),
        dict(zones=bank(['INDUSTRAPPER', 'SPACE DISCO', 'SHOCK  G', 'BEEPER', 'ROLLEYPOLLEY', 'ASK + ANSWER', 'YO BAD SELF',
                         'LO-FIDELIOUS', 'PERKY PANNER', 'CONFORMITY', 'RIVETOID'], group=1),
             name='Beats 112-140', cat='Breaks', defaults=D(r=0.05, space=6)),
        dict(zones=bank(['FRENZY', 'INSISTENT', 'JUNGLE SLOP', 'PAZ JUMP', 'PAZ HUMP', 'RIDE  EM', 'ROLLIN  G', 'SIXTEENY',
                         'ENERGIZER', 'FEVER PITCH', 'CHUGGER-BUG', 'CRANKY', 'COOKIE BEAT', 'MANIACAL'], group=1),
             name='Beats 143-170', cat='Breaks', defaults=D(r=0.05, space=6)),
        dict(zones=bank(['OLD THROAT', 'GRUMPY TALK', 'WOWING TALK', 'PHUNKY TALK', 'BONE TALK', 'DIDJERITALK', 'TALKINRG',
                         'RYE BREAD', 'CHILI WAH', 'LIL BROTHER', 'INA GADA WAH'], group=1),
             name='Talk Box + Live', cat='Breaks', defaults=D(r=0.05, space=8)),
    ])

if __name__ == '__main__':
    build(SPEC)
