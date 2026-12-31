"""Compare the order of the relocation records of the two DLLs, segment by segment.

TLINK lists relocations object record by object record, in descending order inside each, so a
descending run of offsets is one code record (at most 1024 bytes) of one object."""
import struct
import compare


def runs(path):
    ne = compare.NE(path); out = {}
    for s in ne.segs:
        if not s['flags'] & 0x100 or not s['size']: continue
        p = s['start'] + s['size']; rs = []; prev = -1
        for i in range(struct.unpack_from('<H', ne.b, p)[0]):
            at = struct.unpack_from('<H', ne.b, p + 4 + 8 * i)[0]
            if not rs or at > prev: rs.append([])
            rs[-1].append(at); prev = at
        out[s['n']] = rs
    return out


if __name__ == '__main__':
    A, B = runs(compare.ORIG), runs(compare.BUILT)
    for n in A:
        if A[n] == B[n]: print(f'segment {n}: same order'); continue
        print(f'segment {n}: order differs')
        for name, r in (('target', A[n]), ('candidate', B[n])):
            print(f'  {name:9}', ' '.join(f'{x[-1]:x}..{x[0]:x}' for x in r))
