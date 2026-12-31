"""Turn the verified shards of src/ into the uniform one-setting shards the generator reads.

    normalize.write(src, out)

src/ is only read.  Each output shard NAME.c + NAME_map.json is a shard of src/ compiled with one
setting of its PARTxx_UNIT / PARTxx_GROUP switch.  The text edits below undo devices the
isolated-function verifier needed and a whole translation unit does not:

  * near/pascal aliases with an explicit _CS argument, for calls between functions of one
    segment, are the ordinary calls they stand for;
  * argument-casting macros that carry the name of the function they call get a name of their own;
  * K&R definitions become prototypes, with the unprototyped calls cast to say so;
  * __emit__ byte sequences are the 80386 instructions they encode (assembled by TASM).

records.apply() then replaces the partial record views of src/ by whole records.
"""
import json, re
from pathlib import Path

import records
import polish


def once(t, a, b, n=1):
    assert t.count(a) == n, (t.count(a), a)
    return t.replace(a, b)


def knr(t):
    """name(a,b)\nint a;\nregister int b;\n{   ->   name(int a, register int b)\n{"""
    def rep(m):
        decls = {}
        for d in m.group(3).split(';'):
            d = ' '.join(d.split())
            if d: decls[re.search(r'(\w+)$', d).group(1)] = d
        return f'{m.group(1)}(' + ', '.join(decls[a.strip()] for a in m.group(2).split(',')) + ')\n{'
    return re.sub(r'^([\w* \t]+_loadds \w+)\((\w+(?:,\w+)*)\)\n((?:[\w* ]+;\n)+)\{', rep, t, flags=re.M)


def rename_macros(t):
    names = [n for n in re.findall(r'^#define (\w+)\([^)]*\) (?:\1)\(', t, flags=re.M)]
    for n in names:
        lines = t.split('\n'); seen = False
        for i, l in enumerate(lines):
            if re.match(r'#define %s\(' % n, l):
                lines[i] = l.replace(f'#define {n}(', f'#define {n}_ARGS(', 1); seen = True
            elif seen: lines[i] = re.sub(r'\b%s\(' % n, f'{n}_ARGS(', l)
        t = '\n'.join(lines)
    return t


def part01(t):
    return once(knr(t), 'fw_swap_halves((long)s);', '((void (far *)(long))fw_swap_halves)((long)s);')


def part02(t):
    a = t.index('  asm mov ah, 2ch;'); b = t.index(' }\n return self;', a)
    t = t[:a] + ('/* seed: the DOS clock, hours and minutes in the high word, seconds and hundredths below */\n'
                 '  asm mov ah, 2ch\n  asm int 21h\n  asm shl ecx, 16\n  asm mov cx, dx\n  asm les bx, self\n  asm mov es:[bx], ecx\n') + t[b:]
    a = t.index(' asm les bx, self;\n __emit__(0x66,0xba'); b = t.index(' return *self;', a)
    t = t[:a] + ('/* seed = seed * 16807 % 2147483647, through the 64-bit product */\n'
                 ' asm les bx, self\n asm mov edx, 41A7h\n asm mov eax, es:[bx]\n asm mul edx\n'
                 ' asm mov ecx, 7FFFFFFFh\n asm div ecx\n asm mov es:[bx], edx\n') + t[b:]
    assert '__emit__' not in t
    return t


def part05(t):
    t = knr(t)
    # a register parameter, in a prototype definition, is a register variable set from it
    t, n = re.subn(r'register int destroy\)\n\{', 'int flags)\n{\n    register int destroy = flags;', t)
    assert n == 3
    for v in ('game_vtable', 'record_vtable'):      # tables, not functions
        t = once(t, f'extern void far {v}(void);', f'extern void (far * far {v}[])(void);')
    t = re.sub(r'(!|\()sub_3_00d8\(\(long\)p,\(long\)key\)', r'\1((int (far *)(long,long))sub_3_00d8)((long)p,(long)key)', t)
    return t


def part07(t):
    t = rename_macros(t)
    t = once(t, '{ extern char far *near weekdays07[]; return', '{ return')
    t = once(t, '{ extern char far *near hours07[]; return', '{ return')
    t = once(t, 'void far _loadds sub_3_17dc(struct game_config far *self)\n{',
             'extern char far *near weekdays07[];\nextern char far *near hours07[];\nvoid far _loadds sub_3_17dc(struct game_config far *self)\n{')
    return t


def part08(t):
    t = re.sub(r'^extern (?:void|int) near pascal fw_near_4_\w+\([^;]*;\n', '', t, flags=re.M)
    t = re.sub(r'fw_near_4_0410\(&argument,_CS\);\s*_SP\+=4;\s*target=_AX;', 'target=sub_4_0410(&argument);', t)
    t = re.sub(r'fw_near_(4_\w+)\(_CS\)', r'sub_\1()', t)
    assert 'fw_near' not in t and '_CS' not in t
    ext = ('int far _loadds sub_4_0410(int far *);\nint far _loadds sub_4_05e6(void);\nvoid far _loadds sub_4_063a(void);\n')
    return once(t, 'extern int far STATUS;\n', ext + 'extern int far STATUS;\n')


UNITS = [  # output name, source, defines
    ('part01', 'part01', {}), ('part02', 'part02', {}),
    ('part03a', 'part03', {'PART03_UNIT': 7}), ('part03b', 'part03', {'PART03_UNIT': 8}),
    ('part03c', 'part03', {'PART03_UNIT': 9}), ('part03d', 'part03', {'PART03_UNIT': 10}),
    ('part04', 'part04', {}), ('part05', 'part05', {}), ('part06', 'part06', {}),
    ('part07a', 'part07', {'PART07_GROUP': 12}), ('part07b', 'part07', {'PART07_GROUP': 13}),
    ('part07c', 'part07', {'PART07_GROUP': 14}), ('part08', 'part08', {'FW_PART08_C_ONLY': 1})]
VTABLES = {'_base_vtable', '_score_dispatch'}      # defined by the vtable units


def write(src, out):
    out.mkdir(exist_ok=True)
    for f in out.iterdir(): f.unlink()
    names = json.loads((Path(__file__).parent / 'symbols.json').read_text())['symbols']
    expanded = dict(names)
    expanded.update({k+'_ARGS': v+'_ARGS' for k,v in names.items()})
    common = (src / 'common.h').read_text(encoding='latin1').replace('\r\n', '\n')
    (out / 'common.h').write_text(polish.replace_words(records.apply('common', common), expanded), encoding='latin1')
    for name, base, defs in UNITS:
        t = (src / f'{base}.c').read_text(encoding='latin1').replace('\r\n', '\n')
        m = json.loads((src / f'{base}_map.json').read_text())
        if base in globals(): t = globals()[base](t)
        t = records.apply(base, t)
        t = re.sub(r'^([ \t]*asm [^;\n]*?)[ \t]*$', r'\1;', t, flags=re.M)
        if base == 'part06': t = once(t, 'score_destructor far score_dispatch[1] = { sub_3_12b1 };', '')
        if 'units' in m:
            m = m['units'][[7, 8, 9, 10, 11].index(defs['PART03_UNIT'])]
        fns = [f for f in m['functions'] if f['symbol'] not in VTABLES]
        if base == 'part07':
            want = {12: lambda a: a['segment'] == 3 and a['offset'] < 0x1560, 13: lambda a: a['segment'] == 3 and a['offset'] >= 0x1560,
                    14: lambda a: a['segment'] == 4}[defs['PART07_GROUP']]
            fns = [f for f in fns if want(m['symbols'][f['symbol']])]
        sym = {k: v for k, v in m['symbols'].items() if v.get('segment') or v.get('ordinal')}
        records.symbols(base, sym)
        if name == 'part08':
            for off in ('0410', '05e6', '063a'): sym['_sub_4_' + off] = dict(segment=4, offset=int(off, 16))
        t = polish.replace_words(t, expanded)
        sym = {('_' + names.get(k[1:], k[1:]) if k.startswith('_') else names.get(k,k)): v for k,v in sym.items()}
        fns = [dict(f, symbol='_' + names.get(f['symbol'].lstrip('_'), f['symbol'].lstrip('_'))) for f in fns]
        (out / f'{name}.c').write_text(t, encoding='latin1')
        (out / f'{name}_map.json').write_text(json.dumps(dict(symbols=sym, functions=fns, defines=defs), indent=1))
