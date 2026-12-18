"""Minimal Akai S1000 CD reader, driven by the directory listing akaiextract printed."""
import re, struct, mmap, numpy as np

CH = '0123456789 ABCDEFGHIJKLMNOPQRSTUVWXYZ#+-.'
BLK = 8192


def enc(s):
    return bytes(CH.index(c) for c in s.ljust(12)[:12])


def dec(b):
    return ''.join(CH[x] if x < len(CH) else '?' for x in b).rstrip()


def parse_listing(log):
    """-> list of partitions: {name, volumes:[{name, items:[(kind,name,start,size)]}]}"""
    parts = []
    for line in open(log, encoding='latin-1'):
        m = re.match(r'^(\d\d): Partition (\w)', line)
        if m:
            parts.append(dict(name=m.group(2), volumes=[])); continue
        m = re.match(r"^\s+\d+ \(\d+\) '(.*)'\s+\[start=(\d+) - type=\d\]", line)
        if m and parts:
            parts[-1]['volumes'].append(dict(name=m.group(1).strip(), start=int(m.group(2)), items=[])); continue
        m = re.match(r"^\s+(Program|Sample) \d+ \(\d+\) '(.*)' \[start=(\d+) size=(\d+) - type=(\w)\]", line)
        if m and parts and parts[-1]['volumes']:
            parts[-1]['volumes'][-1]['items'].append((m.group(1)[0].lower(), m.group(2), int(m.group(3)), int(m.group(4))))
    return parts


class Image:
    def __init__(self, path, log):
        self.f = open(path, 'rb')
        self.m = mmap.mmap(self.f.fileno(), 0, access=mmap.ACCESS_READ)
        self.parts = parse_listing(log)
        self.base = {}
        for p in self.parts:
            self.base[p['name']] = self._find_base(p)

    def _find_base(self, p):
        # locate a program or sample header by its encoded name; header name lives at byte 3
        for v in p['volumes']:
            for kind, name, start, size in v['items']:
                if len(name) < 6:
                    continue
                key = (b'\x01' if kind == 'p' else b'\x03')
                pat = enc(name)
                pos = 0
                while True:
                    i = self.m.find(pat, pos)
                    if i < 0:
                        break
                    base = i - 3 - start * BLK
                    if base >= 0 and self.m[i - 3:i - 2] == key:
                        return base
                    pos = i + 1
        return None

    def raw(self, part, start, size):
        b = self.base[part] + start * BLK
        return self.m[b:b + size]

    def program(self, part, start, size):
        d = self.raw(part, start, size)
        nkg = (size - 150) // 150
        return d[:150], [d[150 + i * 150:300 + i * 150] for i in range(nkg)]

    def sample(self, part, start, size):
        d = self.raw(part, start, size)
        h = d[:150]
        root = h[2]
        name = dec(h[3:15])
        nloops = h[16]
        ptype = h[19]
        nwords = struct.unpack('<I', h[26:30])[0]
        loops = []
        for k in range(min(nloops, 8)):
            o = 38 + 12 * k
            at = struct.unpack('<I', h[o:o + 4])[0]
            ln = struct.unpack('<I', h[o + 6:o + 10])[0]
            dwell = struct.unpack('<H', h[o + 10:o + 12])[0]
            if ln > 0:
                loops.append((at - ln, at, dwell))
        sr = struct.unpack('<H', h[138:140])[0]
        tune_c, tune_s = struct.unpack('<bb', h[20:22])
        pcm = np.frombuffer(d[150:150 + 2 * nwords], dtype='<i2')
        return dict(name=name, root=root, loops=loops, ptype=ptype, sr=sr, pcm=pcm, tune=(tune_s, tune_c))
