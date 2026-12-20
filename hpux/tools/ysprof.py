#!/usr/bin/env python3
"""ysprof.py - read a dump of hpux/ysprof.c: time by part, top functions, and
the callers of PA-RISC's division millicode.

  ysprof.py [-b BEFORE] DUMP EXE_NM [LIB=LIB_NM ...]

DUMP     the $YSPROF file after kill -USR1: lines "pc rp mrp" (hex), then
         "L <text start> <text end> <path>" for each loaded library.
-b       an earlier dump of the same run: only the samples after it count
         (leaves out the load).
EXE_NM   nm -n --defined-only of the game binary.
LIB=NM   nm -n of a shared library, by its file name, for example
         lib35acda30.2=nm_drv.txt.  HP's OpenGL libraries keep their local
         symbols.  A static function without a symbol gets the name of the
         symbol before it, so names inside the driver can be wrong.

Make the nm files on the HP with /usr/local/pa20_64/bin/nm (GNU nm, ELF-64).
"""
import bisect
import collections
import shutil
import subprocess
import sys

# HP-UX millicode for integer division, and libgcc's 64-bit division
MILLI = {'$$divU', '$$divI', '$$remU', '$$remI', 'normal', 'regular_seq', 'neg_denom',
         'pow2', 'SearchDividend', 'SearchDivisor', 'InnerLoop', 'SignifyRemainder',
         'finish', 'Cleanup', 'ShiftDividend', 'One', 'LongDvrShift', 'BothNonNeg',
         'LongRemShift', 'LongDvdShift', '__divdi3', '__moddi3', '__udivdi3', '__umoddi3'}
LIBGCC = {'__divdi3', '__moddi3', '__udivdi3', '__umoddi3'}
# the text segment of an HP-UX 64-bit shared library starts here in its file
LIB_TEXT_VADDR = 0x4000000000000000


def load_nm(fn):
    s = []
    for line in open(fn, errors='replace'):
        p = line.split()
        if len(p) >= 3 and p[1] in 'TtWw':
            s.append((int(p[0], 16), p[2]))
    s.sort()
    return ([a for a, _ in s], s)


def read_dump(fn):
    samples, libs = [], []
    for line in open(fn):
        if line.startswith('L '):
            p = line.split()
            libs.append((int(p[1], 16), int(p[2], 16), p[3].split('/')[-1]))
        elif line.strip():
            samples.append([int(x, 16) for x in line.split()])
    return samples, libs


def main(av):
    before = None
    if len(av) > 1 and av[0] == '-b':
        before, av = av[1], av[2:]
    if len(av) < 2:
        print(__doc__)
        return 1
    samples, libs = read_dump(av[0])
    if before is not None:
        samples = samples[len(read_dump(before)[0]):]
    exe = load_nm(av[1])
    tabs = {}
    for arg in av[2:]:
        lib, fn = arg.split('=', 1)
        tabs[lib] = load_nm(fn)

    def name(pc):
        if pc < 0xc000000000000000:
            ad, s = exe
            i = bisect.bisect_right(ad, pc) - 1
            return s[i][1] if i >= 0 else '?'
        for a, b, n in libs:
            if a <= pc < b:
                if n in tabs:
                    ad, s = tabs[n]
                    i = bisect.bisect_right(ad, pc - a + LIB_TEXT_VADDR) - 1
                    return n + ':' + (s[i][1] if i >= 0 else '?')
                return n
        return '?'

    libnames = {n for _, _, n in libs}
    flat, div, part = collections.Counter(), collections.Counter(), collections.Counter()
    for smp in samples:
        n = name(smp[0])
        flat[n] += 1
        if n in MILLI:
            part['division millicode'] += 1
            if len(smp) >= 3:
                # millicode returns through gr31 (mrp), a normal call through gr2 (rp)
                r = name(smp[1] if n in LIBGCC else smp[2])
                if r in MILLI:
                    r = name(smp[1])
                div[r] += 1
        elif n.split(':')[0] in libnames:
            part[n.split(':')[0]] += 1
        else:
            part['game'] += 1

    names = list(set(flat) | set(div))
    dem = dict(zip(names, names))
    if shutil.which('c++filt'):
        out = subprocess.run(['c++filt'], input='\n'.join(names),
                             capture_output=True, text=True).stdout.split('\n')
        dem.update(zip(names, out))
    t = max(len(samples), 1)
    print('samples', len(samples), '(one each 10 ms of CPU)')
    for k, v in part.most_common():
        print('  %5.1f%% %s' % (100.0 * v / t, k))
    print('-- top functions')
    for k, v in flat.most_common(40):
        print('%5d %5.1f%% %s' % (v, 100.0 * v / t, dem.get(k, k)[:150]))
    if div:
        print('-- callers of division')
        for k, v in div.most_common(20):
            print('%5d %5.1f%% %s' % (v, 100.0 * v / t, dem.get(k, k)[:150]))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
