"""Native Akai S1000 / S3000 hard-disk / CD-ROM filesystem reader (no akaiextract needed).

Layout (blocks of 8192 bytes):
  partition header: size in blocks at 0, volume directory at 0xCA (100 x 16 bytes: name[12], type[2], start[2]),
                    FAT at 0x6FE (2 bytes per block: next block, 0xC000 = end of file)
  volume directory: 24-byte entries: name[12], res[4], type[1], size[3], start[2], os[2]
  files: S1000 headers are 150 bytes (programs: 150 + 150 per keygroup), S3000 headers are 192 bytes.

Exposes the same interface as akai.Image: .parts, .base, program(), sample()."""
import struct, mmap
import numpy as np
from akai import dec, BLK

VOLDIR = 0xCA
FAT = 0x70A


class AkaiFS:
    def __init__(self, path):
        self.f = open(path, 'rb')
        self.m = mmap.mmap(self.f.fileno(), 0, access=mmap.ACCESS_READ)
        self.parts, self.base, self.fat, self.psize = [], {}, {}, {}
        off, letter = 0, 0
        while off + 3 * BLK < len(self.m) and letter < 26:
            size = struct.unpack('<H', self.m[off:off + 2])[0]
            if size < 4 or size > 0x3FFF:
                break
            name = chr(ord('A') + letter)
            vols = []
            for i in range(100):
                e = self.m[off + VOLDIR + 16 * i: off + VOLDIR + 16 * i + 16]
                vtype, vstart = struct.unpack('<HH', e[12:16])
                if vtype == 0 or vstart == 0:
                    continue
                vols.append(dict(name=dec(e[:12]).strip(), start=vstart, type=vtype, items=[]))
            self.base[name] = off
            self.fat[name] = off + FAT
            self.psize[name] = size
            part = dict(name=name, volumes=vols, size=size)
            for v in vols:
                v['items'] = self._voldir(part, v)
            self.parts.append(part)
            off += size * BLK
            letter += 1

    def _next(self, part, blk):
        w = struct.unpack('<H', self.m[self.fat[part] + 2 * blk: self.fat[part] + 2 * blk + 2])[0]
        if w & 0xC000:
            return None
        return w

    def _chain(self, part, start, nblocks):
        psize = self.psize.get(part, 0)
        out, b, seen = [start], start, {start}
        while len(out) < nblocks:
            n = self._next(part, b)
            if n is None or n == 0 or (psize and n >= psize) or n in seen:
                break
            seen.add(n)
            out.append(n); b = n
        if len(out) < nblocks:          # broken / unwritten FAT: assume contiguous
            out = list(range(start, start + nblocks))
        return out

    def _voldir(self, part, v):
        blocks = self._chain(part['name'], v['start'], 2 if v['type'] == 3 else 1)
        data = b''.join(self.m[self.base[part['name']] + b * BLK: self.base[part['name']] + (b + 1) * BLK] for b in blocks)
        items = []
        for i in range(len(data) // 24):
            e = data[i * 24: i * 24 + 24]
            if any(x > 40 for x in e[:12]) or e[16] == 0 or e[:12] == b'\x00' * 12:
                continue
            ftype = e[16]
            size = int.from_bytes(e[17:20], 'little')
            start = struct.unpack('<H', e[20:22])[0]
            kind = {0xF0: 'p', 0xF3: 's', 0x70: 'p', 0x73: 's'}.get(ftype)
            if kind is None or size == 0 or start == 0 or start >= part['size']:
                continue
            items.append((kind, dec(e[:12]).strip(), start, size))
        return items

    def raw(self, part, start, size):
        nb = (size + BLK - 1) // BLK
        blocks = self._chain(part, start, nb)
        b0 = self.base[part]
        if blocks == list(range(start, start + nb)):
            o = b0 + start * BLK
            return self.m[o:o + size]
        return b''.join(self.m[b0 + b * BLK: b0 + (b + 1) * BLK] for b in blocks)[:size]

    @staticmethod
    def _hsize_program(d, size):
        # S1000: 150 + 150k, S3000: 192 + 192k; header byte 42 = number of keygroups
        nkg = d[42]
        if size == 192 + 192 * nkg:
            return 192
        if size == 150 + 150 * nkg:
            return 150
        return 192 if (size % 192 == 0 and size % 150 != 0) else 150

    def program(self, part, start, size):
        d = self.raw(part, start, size)
        h = self._hsize_program(d, size)
        nkg = (size - h) // h
        return d[:150], [d[h + i * h: h + i * h + 150] for i in range(nkg)]

    def sample(self, part, start, size):
        d = self.raw(part, start, size)
        h = d[:150]
        nwords = struct.unpack('<I', h[26:30])[0]
        hs = 192 if size >= 192 + 2 * nwords and size - 2 * nwords in (192, 193, 194) else 150
        if size - 2 * nwords not in (150, 192):
            hs = 192 if abs(size - 2 * nwords - 192) < abs(size - 2 * nwords - 150) else 150
        root = h[2]
        nloops = h[16]
        loops = []
        for k in range(min(nloops, 8)):
            o = 38 + 12 * k
            at = struct.unpack('<I', h[o:o + 4])[0]
            ln = struct.unpack('<I', h[o + 6:o + 10])[0]
            dwell = struct.unpack('<H', h[o + 10:o + 12])[0]
            if ln > 0:
                loops.append((at - ln, at, dwell))
        sr = struct.unpack('<H', h[138:140])[0]
        tune = struct.unpack('<h', h[20:22])[0] / 256.0   # semitones, 8.8 fixed point (same as keygroup tune)
        n = max(0, min(nwords, (len(d) - hs) // 2))
        pcm = np.frombuffer(d[hs:hs + 2 * n], dtype='<i2')
        return dict(name=dec(h[3:15]), root=root, loops=loops, ptype=h[19], sr=sr, pcm=pcm, tune=(tune, 0))


if __name__ == '__main__':
    import sys
    fs = AkaiFS(sys.argv[1])
    for p in fs.parts:
        print('Partition', p['name'], p['size'], 'blocks')
        for v in p['volumes']:
            progs = [i[1] for i in v['items'] if i[0] == 'p']
            print('  %-12s type=%d  %3d programs %3d samples  %s' % (v['name'], v['type'], len(progs),
                  sum(1 for i in v['items'] if i[0] == 's'), ', '.join(progs[:12])))
