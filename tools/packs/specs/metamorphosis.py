"""Metamorphosis: Spectrasonics Metamorphosis (Eric Persing, 1998), Akai S3000 CDs A, B and C.
Mutated grooves, chopped by Spectrasonics into Groove Control slices (one slice per key, plays in time at the
loop's tempo) plus the whole loops to hold and ride."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from curate import build, D, bank

BANDS = [
    ('53-78', [('JEWELZ A GC', 'Jewelz'), ('SONAR GC', 'Sonar'), ('MOJAVE A GC', 'Mojave'), ('CHURNER GC', 'Churner'),
               ('VIBRTIO A GC', 'Vibratio'), ('CAT+MOUSE GC', 'Cat + Mouse'), ('SNUGBUG A GC', 'Snug Bug'),
               ('GRUNTOID GC', 'Gruntoid'), ('DEEP KN A GC', 'Deep Knee'), ('KHARMOS A GC', 'Kharmos')]),
    ('79-93', [('PHATMARCH GC', 'Phat March'), ('VINYL CH. GC', 'Vinyl Chill'), ('BIG DREDS GC', 'Big Dreds'),
               ('RODENTS A GC', 'Rodents'), ('BASSOMATC GC', 'Bassomatic'), ('CHLORNE A GC', 'Chlorine'),
               ('HOP TRIP GC', 'Hop Trip'), ('RAGGAVNYL GC', 'Raggavinyl'), ('DEMENTOR GC', 'Dementor'),
               ('RIDIMIC A GC', 'Riddimic')]),
    ('94-105', [('ALLEY A GC', 'Alley'), ('RESOLUNGS GC', 'Resolungs'), ('IRONGIANT GC', 'Iron Giant'),
                ('SUBMERGE GC', 'Submerging'), ('PLANET A GC', 'Black Planet'), ('NITEAIR GC', 'Nite Air'),
                ('SID KID GC', 'Sid Kid'), ('GLASSBABY GC', 'Glass Baby'), ('LFO WAHLA GC', 'LFO Wahla'),
                ('MALFUNCTN GC', 'Malfunction')]),
    ('107-115', [('LIL FELLA GC', 'Lil Fella'), ('UNDERGRVE GC', 'Undergroove'), ('INDIATK A GC', 'Indiatek'),
                 ('QUIVERS GC', 'Quivers'), ('SHLUNK A GC', 'Shlunk'), ('BEEHIVE A GC', 'Beehive'),
                 ('TICKER GC', 'Ticker'), ('EKOPLEX A GC', 'Ekoplex'), ('FLITTER GC', 'Flitter'), ('SWUSH A GC', 'Swush')]),
    ('116-164', [('ELECTRN A GC', 'Electron'), ('KOMPRRESS GC', 'Kompress'), ('MAXIBEAT GC', 'Maxibeat'),
                 ('ALLOY A GC', 'Alloy'), ('THROBBIN GC', 'Throbbin'), ('TINFOIL A GC', 'Tinfoil'),
                 ('DEVIANT A GC', 'Deviant'), ('BERLIN A GC', 'Berlin'), ('AGRESSO A GC', 'Agresso'),
                 ('TUBERAIL GC', 'Tuberail'), ('SIREN GC', 'Siren'), ('CARDIAC GC', 'Cardiac')]),
]
LOOPS = {
    '53-78': ['JEWELZ A', 'SONAR', 'MOJAVE A', 'CHURNER', 'VIBRATIO A', 'CAT+MOUSE', 'SNUG BUG A', 'GRUNTOID', 'DEEP KNEE A', 'KHARMOS A'],
    '79-93': ['PHATMARCH', 'VINYL CHILL', 'BIG DREDS', 'RODENTS A', 'BASSOMATIC', 'CHLORINE A', 'HOP TRIP', 'RAGGAVINYL', 'DEMENTOR', 'RIDDIMIC A'],
    '94-105': ['ALLEY A', 'RESOLUNGS', 'IRON GIANT', 'SUBMERGING', 'BLAKPLANET A', 'NITEAIR', 'SID KID', 'GLASS BABY', 'LFO WAHLA', 'MALFUNCTION'],
    '116-164': ['ELECTRON A', 'KOMPRRESS', 'MAXIBEAT', 'TINFOIL A', 'DEVIANT A', 'BERLIN A', 'KINETIC', 'ZAPATISTA', 'CIRCULAR', 'DB POLICE'],
    '107-115': ['LIL FELLA', 'UNDERGROOVE', 'INDIATEK A', 'QUIVERS', 'SHLUNK A', 'BEEHIVE A', 'TICKER', 'EKOPLEX A', 'FLITTER', 'SWUSH A'],
}

patches = []
for band, grooves in BANDS:
    for prog, name in grooves:
        patches.append(dict(prog=prog, name=name, cat=f'Grooves {band} BPM', fixed='keep', oneshot=True,
                            defaults=D(tone=100, r=0.15, echo=0, space=8)))
for band, loops in sorted(LOOPS.items(), key=lambda kv: int(kv[0].split('-')[0])):
    patches.append(dict(zones=bank(loops, group=1), name=f'Loops {band} BPM', cat='Loops',
                        defaults=D(tone=100, r=0.05, space=6)))

SPEC = dict(
    isos=[os.environ.get('ISO_A', '/root/orbit/src/rare/meta-a.iso'), os.environ.get('ISO_B', '/root/orbit/src/rare/meta-b.iso'),
          os.environ.get('ISO_C', '/root/orbit/src/rare/meta-c.iso')],
    name='Metamorphosis', accent='#3DDCC8', motif='waves',
    credit='Spectrasonics Metamorphosis (1998), Akai CD-ROMs A, B + C (archive.org/details/SPEC-AKAICDS)',
    patches=patches)

if __name__ == '__main__':
    build(SPEC)
