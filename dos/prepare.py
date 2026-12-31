"""Generate the whole-DLL build inputs for FW_FTRIV.DLL in build/whole-dll/.

    python3 build/whole-dll/prepare.py

Writes one C unit per original object (its functions in address order, from the verified shards
of src/), one typed C data unit per module data segment, one unit per C++ virtual table (far data
placed in the object's code segment), the module definition, the import libraries' definitions,
BUILD.LNK and RUN.BAT.  src/ and the reference DLL are only read.
"""
import json, re, sys
from hashlib import sha256
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = Path.home().joinpath('agent/dedos')
sys.path.insert(0, str(HERE)); sys.path.insert(0, str(HERE / 'gen'))
import wholedll, implib, normalize

DEDOS = Path.home().joinpath('agent/dedos')
BC31 = DEDOS / 'research/mbbs-62-td/toolchain/BC31'
WGLIB = DEDOS / 'research/etele-wg2/toolchain/WG20DLIB'
DLL = Path.home().joinpath('agent/wgmod/wg312-recovery/registration-reconciliation/remaining/FW_FTRIV/FW_FTRIV.DLL')      # read only
SHA = '6b2addf3099e2f2012d94709d04ca688b4a16491047ac9d279478be59c29e197'
FLAGS = '-c -3 -ml -Od -W-'
# the module's own companion DLLs, imported by ordinal
COMPANIONS = {
    'FW_MSG': {4: 'fw_msg_send'},
    'FW_QSERV': {3: 'fw_qserv_count', 5: 'fw_qserv_ready', 6: 'fw_qserv_get', 7: 'fw_qserv_category', 8: 'fw_qserv_has', 9: 'fw_qserv_next'},
    'FW_ACT': {3: 'fw_act_find', 4: 'fw_act_text', 5: 'fw_act_key', 6: 'fw_act_reset', 7: 'fw_act_next'},
}
EXPORTS = [('_INIT__FTRIV', 0x29d), ('_RELOAD__FW_FTRIV', 0), ('_FW_FTRIV_IGNORED', 0x117), ('_FW_FTRIV_NOTICE', 0xf2),
           ('_FW_FTRIV_IGNORE', 0xcd), ('_FW_FTRIV_FORGOTTEN', 0xa2), ('_FW_FTRIV_REMEMBER', 0x7d), ('_FW_FTRIV_FORGET', 0x58)]
VTABLES = {  # name: (unit, segment, offset, entries, segment name)
    'fw_check_vtable': ('VCHK', 1, 0x218, 3, 'CHECK_TEXT'), 'fw_codec_vtable': ('VCOD', 1, 0x4fc, 3, 'CODEC_TEXT'),
    'fw_btv_vtable': ('VBTV', 1, 0xcee, 1, 'BTVFILE_TEXT'), 'fw_base_vtable': ('VBAS', 1, 0x1190, 15, 'GAMEBASE_TEXT'),
    'fw_game_vtable': ('VGAM', 2, 0x32ab, 15, 'GAME_TEXT'), 'fw_pref_vtable': ('VPRF', 3, 0x537, 1, 'PREFS_TEXT'),
    'fw_score_vtable': ('VSCO', 3, 0x1304, 1, 'SCORES_TEXT'),
}


class Project:
    src = HERE / 'shards'
    dll = DLL
    out = HERE
    shards = [u[0] for u in normalize.UNITS]
    sdk_headers = set()
    source_edits = {}
    # the codec's key: its uses are folded to the constant 0x12, so no code names the byte
    # and the two option records, which the code also reaches member by member
    data_hints = [('part01', (6, 0x0000), 'extern unsigned char codec_key;'),
                  ('part07c', (14, 0x57), 'extern struct identity_config keys;'),
                  ('part07c', (14, 0xc2), 'extern struct game_config config;')]
    extra_symbols = {}
    extra_functions = {n: (v[1], v[2]) for n, v in VTABLES.items()}
    extra_functions['c_init'] = (1, 0)
    always_rename = ['unlink']      # <dos.h> declares its own
    pre_include = []
    pascal_imports = {'dosgetprocaddr', 'dosgetmodhandle'}
    reset_pragmas = ['#pragma option -Od -Z- -k']
    reset_align = []
    functions_unaligned = False
    # objects in link order: code (segment, start, end), data segment loaded, unit names.  Every object
    # has a code segment of its own name; TLINK packs them into the NE segments (limit 8192 bytes)
    # and turns a far call into PUSH CS / CALL NEAR only inside one of them
    objects = [
        dict(name='CHECK', code=(1, 0x1a8, 0x218), data=5, dname='D5', text='CHECK_TEXT', after=['VCHK']),
        dict(name='CODEC', code=(1, 0x224, 0x4fc), data=6, dname='D6', text='CODEC_TEXT', after=['VCOD']),
        dict(name='BTVFILE', code=(1, 0x508, 0xcee), data=None, text='BTVFILE_TEXT', after=['VBTV']),
        dict(name='RANDOM', code=(1, 0xcf2, 0xdc6), data=None, text='RANDOM_TEXT', tasm=True),
        dict(name='MEMORY', code=(1, 0xdc6, 0xe11), data=7, dname='D7', text='MEMORY_TEXT'),
        dict(name='LOGFILE', code=(1, 0xe11, 0x103e), data=8, dname='D8', text='LOGFILE_TEXT'),
        dict(name='GAMEBASE', code=(1, 0x103e, 0x1190), data=None, text='GAMEBASE_TEXT', after=['VBAS']),
        dict(name='GAME', code=(2, 0, 0x32ab), data=9, dname='D9', text='GAME_TEXT', after=['VGAM']),
        dict(name='USERFLAG', code=(3, 0, 0x89), data=None, text='USERFLAG_TEXT'),
        dict(name='PREFS', code=(3, 0x89, 0x537), data=10, dname='D10', text='PREFS_TEXT', after=['VPRF']),
        dict(name='CHANNEL', code=(3, 0x53b, 0xe1f), data=None, text='CHANNEL_TEXT'),
        dict(name='SCORES', code=(3, 0xe1f, 0x1304), data=11, dname='D11', text='SCORES_TEXT', after=['VSCO']),
        dict(name='TEXTUTIL', code=(3, 0x1308, 0x1560), data=12, dname='D12', text='TEXTUTIL_TEXT'),
        dict(name='CONFIG', code=(3, 0x1560, 0x1a9f), data=13, dname='D13', text='CONFIG_TEXT'),
        dict(name='FTRIV', code=(4, 0, 0x2db2), data=14, dname='D14', text='FTRIV_TEXT',
             own_spans=[(0x57, 0xc2), (0xc2, 0x17c)]),
    ]

    def __init__(self):
        assert sha256(DLL.read_bytes()).hexdigest() == SHA
        normalize.write(ROOT / 'src', self.src)
        self.functions = []; self.symbol = {}; self.where = {}
        for sid in self.shards:
            m = json.loads((self.src / f'{sid}_map.json').read_text())
            for f in m['functions']:
                a = m['symbols'][f['symbol']]; key = (a['segment'], a['offset'])
                assert key not in self.where, key
                self.functions.append((*key, f['size'], sid)); self.where[key] = sid
                self.symbol[key] = f['symbol'].lstrip('_')
        self.functions.sort()
        assert len(self.functions) == 199, len(self.functions)
        for o in self.objects:
            seg, at, end = o['code']
            for s, off, n, sid in self.functions:
                if s == seg and o['code'][1] <= off < end:
                    assert at <= off <= at + 16, (o['name'], hex(at), hex(off)); at = off + n
            assert at == end, (o['name'], hex(at))
        self.imports = implib.read(WGLIB / 'GALIMP.LIB'); self.imports.update(implib.read(WGLIB / 'GSBLIMP.LIB'))
        self.companions = {(m, o): '_' + n for m, d in COMPANIONS.items() for o, n in d.items()}
        self.imports.update(self.companions)
        self.imports.update({('DOSCALLS', 45): '_dosgetprocaddr', ('DOSCALLS', 47): '_dosgetmodhandle'})
        self.sdk_typenames = {'FILE', 'size_t', 'va_list'}

    def include_dirs(self, sid): return [self.src]
    def owner(self, seg, off): return self.where.get((seg, off))
    def owned_name(self, addr, name): return self.symbol.get((addr[1], addr[2])) == name

    def in_object(self, obj, seg, off):
        c = obj['code']
        return c[0] == seg and c[1] <= off < c[2]

    def defines(self, sid, obj):
        return json.loads((self.src / f'{sid}_map.json').read_text())['defines']

    def import_name(self, module, ordinal): return self.imports[(module, ordinal)][1:].lower()
    def known_sdk(self, name): return False


crlf = lambda s: s.replace('\n', '\r\n').encode('latin1')


def segopts(o):
    """The object's code segment, and a data segment of its own that _loadds functions load."""
    n = o['name'][:5]
    return (f'-zC{o["text"]} -zR{n}_DATA -zTFAR_DATA -zS{n}_GRP -zD{n}_DATA -zG{n}_GRP -zBFAR_DATA\n'
            f'-zE{n}_DATA -zFFAR_DATA -zH{n}_GRP')


def vtables(ne, g):
    for name, (unit, seg, off, count, text) in VTABLES.items():
        rows = []
        for i in range(count):
            r = next(r for r in ne.rels if r['seg'] == seg and r['off'] == off + 4 * i)
            assert r['type'] == 3 and r['target'][0] == 'int'
            rows.append(g.fn_name[r['target'][1:]])
        ext = ''.join(f'extern void far {n}();\n' for n in sorted(set(rows)))
        (HERE / f'{unit}.C').write_bytes(crlf(
            f'/* {unit}.C: virtual table at {seg:04}:{off:04X}, kept in the code segment. */\n{ext}\n'
            f'void (far * far {name}[{count}])() = {{\n  ' + ',\n  '.join(rows) + '\n};\n'))
# far data in the object's code segment, class CODE; that segment is in no group, or TLINK
        # would not pack it
        (HERE / f'{unit}.CFG').write_bytes(crlf(f'-c -ml\n-zC{text} -zE{text} -zFCODE\n-zR{unit}_DATA -zTFAR_DATA -zS{unit}_GRP '
                                                f'-zD{unit}_DATA -zG{unit}_GRP -zBFAR_DATA\n'))


def main():
    for stale in list(HERE.glob('*.C')) + list(HERE.glob('*.CFG')) + list(HERE.glob('*.DEF')): stale.unlink()
    p = Project()
    g = wholedll.Generator(p)
    for r in g.run(): print(r)
    print(f'{len(g.log)} notes in GENERATE.LOG')
    rep = getattr(g, 'data_report', [])
    if rep:
        at = next(i for i, l in enumerate(rep) if l.startswith('all data units'))
        for l in rep[at:]:
            if not l: break
            print(l)
    vtables(g.ne, g)
    # the main object registers its constructor and destructor calls with the start-up code
    f = HERE / 'FTRIV.C'
    f.write_text(f.read_text(encoding='latin1') + '\n/* start-up and exit records (segments _INIT_ and _EXIT_) */\n'
                 '#pragma startup sub_4_2d6e 32\n#pragma exit sub_4_2d8e 32\n', encoding='latin1')
    (HERE / 'FW_FTRIV.DEF').write_bytes(crlf(
        "LIBRARY FW_FTRIV\nPROTMODE\nDESCRIPTION 'FW_FTRIV.DLL'\nEXPORTS\n"
        + ''.join(f'     {n}=_{g.fn_name[(4, off)].upper()}\n' for i, (n, off) in enumerate(EXPORTS))))
    by_mod = {}
    for (mod, ordinal), name in sorted(p.imports.items()): by_mod.setdefault(mod, []).append((ordinal, name))
    implibs = [('FWMSG', 'FW_MSG'), ('FWQSERV', 'FW_QSERV'), ('FWACT', 'FW_ACT'), ('GALIMP', 'MAJORBBS'), ('GSBLIMP', 'GALGSBL')]
    for stem, mod in implibs:
        d = [f'LIBRARY {mod}', 'EXPORTS'] + [f'    {name.upper()} @{ordinal}' for ordinal, name in by_mod[mod]]
        for (m, ordinal), names in sorted(g.import_alias.items()):
            if m == mod: d += [f'    _{n.upper()} @{ordinal}' for n in sorted(names)]
        (HERE / f'{mod}.DEF').write_bytes(crlf('\n'.join(d) + '\n'))
    bat = ['@echo off', 'set PATH=b:\\bin']; objs = []
    for o in p.objects:
        n = o['name']
        # huge model, for the unit TASM assembles: DS is loaded from the module's own segment by
        # name, not through a group (TASM's group fix-up makes TLINK mark the relocation additive)
        flags = f'{FLAGS.replace("-ml", "-mh")}\n-Ib:\\include\n' if o.get('tasm') else None
        (HERE / f'{n}.CFG').write_bytes(crlf(flags or f'{FLAGS}\n{segopts(o)}\n-Ib:\\include\n'))
        if o.get('tasm'):
            bat += [f'b:\\bin\\bcc @{n}.CFG -S {n}.C > {n}.LOG', f'b:\\bin\\tasm /ml {n}.ASM,{n}.OBJ >> {n}.LOG']
        else: bat.append(f'b:\\bin\\bcc @{n}.CFG {n}.C > {n}.LOG')
        objs.append(n)
        if o.get('dname'):
            bat.append(f'b:\\bin\\bcc @{n}.CFG {o["dname"]}.C > {o["dname"]}.LOG'); objs.append(o['dname'])
        for v in o.get('after', ()):
            bat.append(f'b:\\bin\\bcc @{v}.CFG {v}.C > {v}.LOG'); objs.append(v)
    bat += [f'b:\\bin\\implib {stem}.LIB {mod}.DEF > {stem}.LOG' for stem, mod in implibs]
    bat += ['b:\\bin\\tlink @BUILD.LNK > LINK.LOG',
            'if errorlevel 1 goto failed', 'echo 0 > LINK.RC', 'goto done', ':failed', 'echo 1 > LINK.RC', ':done', 'exit']
    (HERE / 'RUN.BAT').write_bytes(crlf('\n'.join(bat) + '\n'))
    (HERE / 'BUILD.LNK').write_bytes(crlf('p:\\c0phdll +\n' + ' +\n'.join(objs) + '\nFW_FTRIV.DLL\nFW_FTRIV.MAP /m\n'
                                          'p:\\phapi FWMSG FWQSERV FWACT GALIMP GSBLIMP b:\\lib\\ch /Twd /s /n /P\nFW_FTRIV.DEF\n'))


if __name__ == '__main__':
    main()
    import polish
    polish.apply()
