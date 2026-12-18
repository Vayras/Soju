"""Turn any Akai S1000/S3000 CD image into a soju pack.

    python3 tools/packs/akai_cd.py <iso> "<Pack Name>" "#ACCENT" "<credit>" [motif] [--no-octave]

Every program becomes a patch (A/B/C families merged as velocity splits); keymaps, velocity, tuning, pan and loops
come from the disc. Octave remapping by ear is on unless --no-octave."""
import os, re, subprocess, sys
sys.path.insert(0, os.path.dirname(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
import synclavier as S
from sojupack import SojuPack

OUT = os.environ.get('PACKS_OUT', '/root/orbit/soju-packs')


def listing(iso):
    log = iso + '.listing.txt'
    if not os.path.exists(log):
        r = subprocess.run(['akaiextract', iso, '/tmp/_akai_no_extract'], input='n\n', capture_output=True, text=True, errors='replace')
        open(log, 'w').write(r.stdout)
    return log


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    iso, name, accent, credit = args[:4]
    motif = args[4] if len(args) > 4 else 'rings'
    octave = '--no-octave' not in sys.argv
    disc = S.Disc(iso, listing(iso))
    pk = SojuPack(name, accent, credit, motif=motif)
    report = []
    for part in disc.img.parts:
        if disc.img.base.get(part['name']) is None:
            print('  (partition', part['name'], 'not located, skipped)'); continue
        for vol in part['volumes']:
            kept = []
            for base, progs in S.families(vol).items():
                up = base.upper()
                if re.search(r'NO VEL|DBL', up): continue
                try:
                    zones = S.build_patch(disc, part, vol, progs)
                except Exception as e:
                    print('  skip', base, e); continue
                if not zones: continue
                sset = {z.src for z in zones}
                if any(sset <= k for k in kept): continue
                kept.append(sset)
                shift = S.octave_vote(zones) if octave else 0
                for z in zones: z.root += shift
                nm, cat = S.nice(base), S.category(base)
                existing = [p.name for p in pk.patches]
                if nm in existing: nm = f'{nm} {sum(1 for n in existing if n.startswith(nm)) + 1}'
                vel = 0.85 if cat in ('Pianos', 'Electric Pianos', 'Clavs') else 0.6
                pk.add_patch(nm, cat, zones, gain=S.patch_level(zones), velocity=vel)
                report.append((nm, cat, len(zones), shift, S.pitch_report(nm, zones)))
    print(pk.write(OUT), len(pk.patches), 'patches')
    for r in report:
        print('  %-26s %-16s zones=%-3d shift=%+d %s' % (r[0], r[1], r[2], r[3], ('PITCH? ' + str(r[4])) if r[4] else ''))


if __name__ == '__main__':
    main()
