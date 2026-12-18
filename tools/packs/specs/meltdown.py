"""Meltdown: ILIO Analog Meltdown (Akai S3000 CD). Moog modular, Minimoog and friends, recorded by ILIO in the 90s."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from curate import build, D, kit_from_programs

CY1 = ['CYBJABBER1MW', 'CYBJABBER3MP', 'CYBJABBER4CS', 'CYBJABBER5MW', 'CYBJABBER6MW', 'UNDERWATERMW', 'ROBOTALK CS',
       'ROBOGIGLE1MW', 'ROBOCALLS2MW', 'S AND H 1MW', 'CYB KNOCKSMW', 'CYBGARGLE CS', 'CYBBARK CS', 'FACTORYLP MW',
       'CYBERSAW MW', 'CYBERTOOL1MW', 'CYBERTOOL2MW', 'CYBERTOOL3MW', 'ROBO S H MW']
CY2 = ['CYBMOTOR1MW', 'CYBSTART1MW', 'CYBSPUTER1MW', 'CYBSTUTER1CS', 'CYBHORSE1CS', 'CYFLUTTER1MP', 'CYFLUTTER2MP',
       'CBRHORSEC4MW', 'CYBERTOMSMW', 'CYFLUTTER3MW', 'CYBERECHO MW', 'CYBKNOCKS CS', 'CYBSANDS  CS', 'CYBWOBBLE1MW',
       'CYBWOBBLE2MW', 'CYBWOBBLE3CS']
BEAM = ['BEAMPLAY 1CS', 'BEAMPLAY 2CS', 'BPLAY 3CSMP', 'BEAMPLAY 4CS', 'BEAMPLAY 5CS', 'BEAMPLAY 6CS', 'THRUST 9CS',
        'FEDERATIONCS', 'THRUSTBME1CS', 'LOWHIBEAM1CS', 'BEAMPLAY15CS', 'FLASHBEAM1CS']

SPEC = dict(
    iso=os.environ.get('ISO', '/root/orbit/src/akai/analog-meltdown.iso'),
    name='Meltdown', accent='#FF6A3D', motif='waves',
    credit='ILIO Analog Meltdown, Akai S3000 CD (archive.org/details/ilio-analog-meltdown)',
    patches=[
        # pads
        dict(prog='POPPAD 1', name='Pop Pad', cat='Pads', defaults=D(tone=78, a=0.6, r=2.4, motion=30, space=42)),
        dict(prog='POWER 1CS', name='Power Pad', cat='Pads', defaults=D(tone=85, a=0.25, r=1.8, motion=24, echo=10, space=38)),
        dict(prog='SOUNDTRK 2CS', name='Soundtrack', cat='Pads', defaults=D(tone=70, a=0.9, r=3.5, motion=20, echo=14, space=55)),
        dict(prog='BLSTGS VCS4', name='Bell Strings', cat='Pads', defaults=D(tone=82, a=0.05, r=2.6, motion=18, echo=12, space=48)),
        dict(prog='XWIDEVCS17MW', name='Bell Strings Wide', cat='Pads', defaults=D(tone=74, a=0.4, r=3.2, motion=26, space=52)),
        dict(prog='PANVOLTS1MP', name='High Voltage', cat='Textures', defaults=D(tone=80, a=0.3, r=2.5, motion=10, echo=20, space=45)),
        # synths
        dict(prog='XF1 3VCS1CS', name='LA Moog', cat='Synths', defaults=D(tone=88, r=0.6, motion=8, echo=12, space=26)),
        dict(prog='XF2 2VCS  1C', name='LA Moog II', cat='Synths', defaults=D(tone=86, r=0.7, motion=12, echo=12, space=28)),
        dict(prog='JUMP 1', name='Jump', cat='Synths', defaults=D(tone=84, r=0.9, motion=16, echo=18, space=30)),
        dict(prog='TOMS 6CS', name='Sawyer', edge=40, cat='Synths', defaults=D(tone=80, r=1.0, motion=12, echo=10, space=30)),
        dict(prog='MCLEAD VCS3', name='Maniac', cat='Synths', defaults=D(tone=86, r=0.5, motion=8, echo=16, space=24)),
        dict(prog='MADGUITAR1MP', name='Mad Guitar', cat='Synths', defaults=D(tone=76, r=0.8, motion=20, echo=20, space=30)),
        dict(prog='BITES VCS 4', name='Bites', cat='Keys', defaults=D(tone=82, r=0.7, motion=10, echo=14, space=26)),
        # leads
        dict(prog='KEVI LEAD1', name='Kevi Lead', cat='Leads', defaults=D(tone=82, r=0.35, motion=10, echo=22, space=24)),
        dict(prog='KEVIILEAD1', name='Kevi Lead II', cat='Leads', defaults=D(tone=84, r=0.35, motion=12, echo=20, space=24)),
        dict(prog='MUTEMOOG 1', name='Mute Moog', cat='Leads', defaults=D(tone=76, r=0.3, motion=6, echo=18, space=22)),
        dict(prog='HARMOOG 1', name='Harmonic Moog', cat='Leads', defaults=D(tone=84, r=0.4, motion=14, echo=20, space=26)),
        dict(prog='GRITTY 1CS', name='Gritty', cat='Leads', defaults=D(tone=66, r=0.3, motion=6, echo=16, space=20)),
        dict(prog='TUBES 1MWCS', name='Tubes', cat='Leads', defaults=D(tone=82, r=0.4, motion=10, echo=18, space=24)),
        dict(prog='WINELINE 1', name='Wine Line', cat='Leads', defaults=D(tone=80, r=0.5, motion=14, echo=22, space=28)),
        dict(prog='HAMMERLEAD5', name='Hammer Lead', cat='Leads', defaults=D(tone=60, r=0.3, motion=4, echo=14, space=20)),
        dict(prog='HAUNTED 1MW', name='Haunted', cat='Leads', defaults=D(tone=78, r=0.6, motion=18, echo=26, space=34)),
        dict(prog='SURGSOLO 1CS', name='Surge Solo', cat='Leads', defaults=D(tone=82, r=0.6, motion=10, echo=24, space=30)),
        dict(prog='WEAPON 1  ST', name='Weapon', cat='Leads', defaults=D(tone=78, r=0.4, motion=8, echo=18, space=24)),
        dict(prog='SH1 ST1', name='SH Energy', cat='Leads', defaults=D(tone=90, r=0.5, motion=10, echo=20, space=26)),
        # bass + keys
        dict(prog='MOOG BASS 1', name='Moog Bass', cat='Basses', defaults=D(tone=72, r=0.15, motion=0, echo=0, space=6)),
        dict(prog='DX CLAV 1', name='DX Clav', cat='Keys', defaults=D(tone=80, r=0.4, motion=12, echo=12, space=22)),
        dict(prog='EP ST1', name='Moog EP', cat='Electric Pianos', defaults=D(tone=84, r=0.6, motion=22, echo=10, space=28)),
        # voices
        dict(prog='DX VOX1 1MP', name='DX Vox', cat='Voices', defaults=D(tone=80, a=0.2, r=2.0, motion=20, echo=10, space=44)),
        dict(prog='DX VOX2 3BC', name='DX Vox II', cat='Voices', defaults=D(tone=78, a=0.3, r=2.2, motion=24, echo=10, space=46)),
        dict(prog='DX VOX3 1', name='DX Vox III', cat='Voices', defaults=D(tone=76, a=0.4, r=2.6, motion=20, echo=14, space=50)),
        # fx + atmospheres
        dict(prog='ONTHEBUBLE1', name='On The Bubble', cat='Textures', defaults=D(tone=84, r=1.5, motion=10, echo=24, space=40)),
        dict(prog='GUP ST1MPMW', name='Going Up', edge=40, cat='FX', defaults=D(tone=86, r=2.0, echo=16, space=40)),
        dict(prog='RISE  1CS', name='Riser', cat='FX', defaults=D(tone=80, r=2.0, echo=14, space=40)),
        dict(prog='PSYCHO 2MW', name='Psycho', cat='FX', defaults=D(tone=84, r=1.0, motion=10, echo=24, space=34)),
        dict(prog='BURST 5CS', name='Burst', fixed=True, cat='FX', defaults=D(tone=80, r=1.2, echo=12, space=30)),
        dict(prog='GONGSTER 2CS', name='Gongster', cat='Bells', defaults=D(tone=86, r=3.0, motion=8, echo=12, space=46)),
        dict(prog='SPACERACE 1', name='Space Race', cat='FX', defaults=D(tone=88, r=2.0, echo=18, space=40)),
        # kits
        dict(zones=kit_from_programs(CY1), name='Cyborg Kit', cat='Kits', oneshot=True, defaults=D(tone=92, r=0.3, echo=10, space=18)),
        dict(zones=kit_from_programs(CY2), name='Cyborg Motors', cat='Kits', oneshot=True, defaults=D(tone=90, r=0.3, echo=8, space=20)),
        dict(zones=kit_from_programs(BEAM), name='Beam Me Up', cat='Kits', oneshot=True, defaults=D(tone=88, r=0.3, echo=14, space=30)),
    ])

if __name__ == '__main__':
    build(SPEC)
