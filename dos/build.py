"""Build FW_FTRIV.DLL (Farwest Trivia 5.00, Worldgroup 3 DOS), headless, and compare it with the original.

    python3 build/whole-dll-500-dos/build.py [--errors=N] [-w]

Removes every generated file, stages the vendor files (prepare.py), compiles, links, compares.
Exits 0 only if everything compiled and linked and the DLL is byte-identical."""
import subprocess, sys
from hashlib import sha256
from pathlib import Path
sys.dont_write_bytecode = True
import dos, prepare

HERE = Path(__file__).resolve().parent
for pat in ('*.OBJ', '*.obj', '*.LOG', '*.LIB', '*.MAP', '*.DLL', '*.DEF', '*.CFG', '*.LNK', '*.BAT', '*.ASM', 'LINK.RC', 'FWMSG.*'):
    for stale in HERE.glob(pat): stale.unlink()
prepare.main()
rc = dos.run(HERE, 'RUN.BAT', 900)
read = lambda n: next((p.read_text('cp437', 'replace') for p in HERE.iterdir() if p.name.upper() == n.upper()), '')
limit = next((int(a.split('=')[1]) for a in sys.argv if a.startswith('--errors=')), 12)
bad = 0
for o in prepare.OBJECTS:
    lines = read(o + '.LOG').splitlines()
    errs = [l for l in lines if l.startswith(('Error', 'Fatal'))]
    warn = [l for l in lines if l.startswith('Warning')]
    made = any(p.name.upper() == o + '.OBJ' for p in HERE.iterdir())
    bad += bool(errs or not made)
    print(f'{o}: {len(errs)} errors, {len(warn)} warnings, object {"made" if made else "MISSING"}')
    for l in errs[:limit] + (warn if '-w' in sys.argv else []): print('   ', l)
c0 = HERE / 'C0WGDLL.OBJ'
if not c0.exists() or sha256(c0.read_bytes()).hexdigest() != prepare.C0OBJ_SHA: bad += 1; print('C0WGDLL.OBJ is not the expected object')
code = read('LINK.RC').strip() or '?'
print(f'dosbox exit {rc}; TLINK exit {code}')
for l in [l for l in read('LINK.LOG').splitlines() if l.strip()][:40]: print('   ', l)
dll = HERE / 'FW_FTRIV.DLL'
if bad or rc or code != '0' or not dll.exists(): sys.exit(1)
same = subprocess.run(['cmp', '-s', str(dll), str(prepare.DLL)]).returncode
print(f'FW_FTRIV.DLL {dll.stat().st_size} bytes, sha256 {sha256(dll.read_bytes()).hexdigest()}, cmp -s exit {same}')
sys.exit(same)
