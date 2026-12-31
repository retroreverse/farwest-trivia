"""Write src/FTMSG.H: the option and message numbers of FW_FTRIV.MSG.

    python3 -I tools/genmsg.py

A number is the position of the option or message in the .MSG file, not counting LANGUAGE.
"""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def entries(path):
    """The names of every NAME {text} of a .MSG file; ~} is a brace within the text."""
    text = path.read_bytes().decode('latin1')
    out, pos = [], 0
    while (start := text.find('{', pos)) >= 0:
        end = start + 1
        while True:
            end = text.index('}', end)
            if text[end - 1] != '~':
                break
            end += 1
        name = re.search(r'(?m)^([A-Z][A-Z0-9]*)[ \t]*$', text[pos:start])
        if name:
            out.append(name[1])
        pos = end + 1
    return out


def main():
    rows = [n for n in entries(ROOT / 'ref/FW_FTRIV.MSG') if n != 'LANGUAGE']
    out = ['/* FTMSG.H: option and message numbers of FW_FTRIV.MSG.',
           '   Written by tools/genmsg.py; the position in the file is the number. */', '']
    out += [f'#define {name:<8} {n}' for n, name in enumerate(rows)]
    (ROOT / 'src/FTMSG.H').write_bytes('\r\n'.join(out + ['']).encode())
    print(f'{len(rows)} numbers')


if __name__ == '__main__':
    main()
