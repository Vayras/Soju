"""Shared builder for Spectrasonics' Classic Drumming Series discs (Backbeat, Retro Funk): '<bpm>-<NAME>' loop folders,
each followed by its Groove Control ('... GC') folders."""
import re
from curate import D, groove_kits, groove_bands, auto_bands


def patches(src, fix, per=48):
    kits = groove_kits(src, fix, skip=r'GC$|^LISTEN')
    out = [dict(zones=f, name=f'Grooves {label} BPM', cat='Groove Sets', defaults=D(tone=100, r=0.06, space=3))
           for label, f, ks in groove_bands(kits, auto_bands(kits, per=per))]
    done = set()
    for di, disc in enumerate(src.discs):
        last = None
        for part in disc.img.parts:
            for vol in part['volumes']:
                m = re.match(r'\s*(\d{2,3})-(.+?)\s*$', vol['name'])
                if not m: continue
                bpm, raw = int(m.group(1)), ' '.join(m.group(2).split())
                if not raw.endswith('GC'):
                    last = (bpm, fix.get(raw, raw.title())); continue
                if re.search(r'\bB GC$', raw) or not last or last[0] != bpm or last in done: continue
                progs = [it[1] for it in vol['items'] if it[0] == 'p']
                if progs:
                    done.add(last)
                    out.append(dict(prog=f'{progs[0]}@{di}', name=f'{last[1]} GC {bpm}', cat='Groove Control', fixed='keep',
                                    oneshot=True, defaults=D(tone=100, r=0.12, space=3)))
    return out
