"""Fail closed on readability, layout documentation and exact-build regressions.

python3 audit.py             # generated source audit
python3 audit.py --verify    # delete generated sources/objects, regenerate, build,
                            # compare all functions, relocation order and whole DLL
"""
import argparse, hashlib, json, re, subprocess, sys
from pathlib import Path
import polish
from csplit import split, tokens
from cdecl import Decl

HERE = Path(__file__).resolve().parent
SHA = '6b2addf3099e2f2012d94709d04ca688b4a16491047ac9d279478be59c29e197'
REFERENCE = Path.home().joinpath('agent/wgmod/wg312-recovery/registration-reconciliation/remaining/FW_FTRIV/FW_FTRIV.DLL')


def audit():
    addresses = json.loads((HERE/'FUNCTIONS.JSON').read_text())
    seen = set(); placeholder_count = 0; jumps = 0; fields = 0; asm_functions = []
    units = sorted(list(HERE.glob('*.C')) + list(HERE.glob('*.H')))
    assert len(units) == 32, len(units)
    for path in units:
        text = path.read_text('latin1')
        for n in polish.PLACEHOLDER.findall(text):
            if n.split('__')[0] not in polish.ALLOW:
                raise AssertionError(f'{path.name}: placeholder {n}')
        for kind,a,b in tokens(text):
            if kind == 'word':
                assert not re.match(r'(?:p\d+_(?:s\d|majorbbs_|galgsbl_)|fw_(?:code_|data_|embedded_)|text\d+_)',text[a:b]), (path.name,text[a:b])
        assert '__emit__' not in text, path.name
        assert not re.search(r'(?:0x[0-9a-fA-F]{2}\s*,\s*){2}0x[0-9a-fA-F]{2}\b',text), path.name
        assert not re.search(r'(?:\\x[0-9a-fA-F]{2}){3}',text), path.name
        for m in re.finditer(r'\bstruct\s+\w+\s*\{([^{}]*)\}',text,re.S):
            clean = re.sub(r'/\*.*?\*/','',m[1],flags=re.S)
            expected = sum(len(Decl(field+';').decls) for field in clean.split(';') if field.strip())
            assert expected == len(re.findall(r'/\* \+0x[0-9A-F]+ \*/',m[1])), path.name
            fields += expected
        previous = ''
        for item in split(text):
            if item[0] == 'func':
                name = item[2]; assert name not in seen, name
                seen.add(name); seg,off = addresses[name]
                assert re.search(r'Original address: %02X:%04X\.\s*\*/\s*$'%(seg,off),previous), name
                if re.search(r'\basm\b',item[1]):
                    asm_functions.append(name)
                    assert 'Authentic original inline asm:' in previous, name
                for line in item[1].splitlines():
                    if re.search(r'\bgoto\s+\w+;',line):
                        jumps += 1
                        assert '/* (sic) BCC ' in line, (name,line)
            previous = item[1]
    # Intermediate shard files must be readable too. Their mutually exclusive
    # unit branches repeat functions, so the 199-definition count belongs to TUs.
    for path in (HERE/'shards').glob('*'):
        if path.suffix not in ('.c','.h'): continue
        for n in polish.PLACEHOLDER.findall(path.read_text('latin1')):
            assert n.split('__')[0] in polish.ALLOW, (path.name,n)
    assert len(seen) == 199, len(seen)
    assert sum(p.read_text('latin1').count('Original address:') for p in units) == 199
    assert set(asm_functions) == {'random_init_clock','random_next','dos_file_exists','string_copy_zero_fill'},asm_functions
    assert jumps == 8, jumps
    dll = (HERE/'FW_FTRIV.DLL').read_bytes()
    assert len(dll) == 65206 and hashlib.sha256(dll).hexdigest() == SHA
    assert dll == REFERENCE.read_bytes()
    print(f'AUDIT PASS: {len(units)} units; 0 placeholders; 199 addressed function comments; {fields} member offsets; {jumps} documented gotos; 4 authentic asm routines')
    print('SHA-256 '+SHA)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--verify',action='store_true')
    args=parser.parse_args()
    if args.verify:
        # Prove generation does not depend on previously polished sources.
        for pattern in ('*.C','*.H','*.OBJ','*.ASM','*.LIB','*.CFG','*.DEF','*.MAP','*.DLL'):
            for path in HERE.glob(pattern):path.unlink()
        for path in (HERE/'shards').iterdir():path.unlink()
        for command in ([sys.executable,'build.py'],[sys.executable,'compare.py','--functions'],
                        [sys.executable,'relocorder.py'],['cmp','-s',str(REFERENCE),'FW_FTRIV.DLL']):
            subprocess.run(command,cwd=HERE,check=True)
    audit()


if __name__ == '__main__':
    main()
