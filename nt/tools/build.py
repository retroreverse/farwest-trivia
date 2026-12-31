"""Build FW_FTRIV.DLL (Farwest Trivia 5.00 for Worldgroup NT) from src/.

    python3 -I tools/build.py            clean rebuild and comparison with ref/FW_FTRIV.DLL
    python3 -I tools/build.py link       link the objects of the last build again

Borland C++ 5.0 (BCC32, TLINK32, IMPLIB) under Wine, in a private prefix of this folder.
TLINK32 runs under libfaketime, for the date it writes in the PE header.
"""
import datetime
import hashlib
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC, OBJ, OUT = ROOT / 'src', ROOT / 'obj', ROOT / 'out'
PREFIX = ROOT / 'wineprefix'
DEDOS = Path(os.environ.get('RETRO_WORKSPACE', '.'))
BC = DEDOS / 'research/nt-gsbl/toolchain/BC5'
HEADERS = DEDOS / 'reconstructions/lord-nt-decomp/vendor/inc'
SDK = DEDOS / 'research/elwynor-rebuilds/ezeglobs/build/nt-sdk'
COMPANIONS = DEDOS.parent / 'wgmod/wg312-recovery/registration-reconciliation/extra-nt/fwtriv/unpacked'
FAKETIME = DEDOS / 'research/elwynor-rebuilds/ezedmpst/classic/EZEDMPST/libfaketime.so.1'
TOOLS = {   # Borland C++ 5.0, files of 8 August 1996
    'BIN/BCC32.EXE': '34a8deaee43b94d2c2ef7919f59fb1161d64b8d9d36309f0f9bf9135b9c97370',
    'BIN/TLINK32.EXE': '03d8266d0440887f3e5051d41f0a0153813cf73a308ae196e7b98ec035bf5a42',
    'LIB/C0D32.OBJ': '3626425f2b6d1b1aade696f555d6657e91bac6e3437992b748e29920e6f057d5',
    'LIB/CW32MTI.LIB': '11b4d505c65a933bb19cf6596462419be61cf96f8db04c925c15d05f1cadf972',
    'LIB/IMPORT32.LIB': '56cae9cce5fb49f6ba2b4fb24e0a2f9f14614118d715c5e09dd5410e33c09546',
}
REF = ROOT / 'ref/FW_FTRIV.DLL'
REFSHA = 'bef4cccb3eba953a5d797192884eb2d24efdd95cdef27645512efbbb56f3966b'
LINKED = datetime.datetime(1997, 12, 9, 12, 27, 34)     # the time in the PE header of the reference

FLAGS = '-c -w- -3 -a4 -WM -D_RTLDLL -d -K -k- -DGCWINNT'.split()
MODULES = ['FW_FTCFG', 'FW_FTSTS', 'FW_FTUTL', 'FW_FTHGH', 'FW_TPREF', 'FW_FTGAM', 'FW_FTRIV', 'FW_MEM',
           'FW_ACODE', 'FW_BTV', 'FW_RND', 'FW_LOG', 'FW_OUT', 'FW_GAME', 'GTCINFO', 'FW_DEBUG']


def win(path):
    return 'Z:' + str(path).replace('/', '\\')


def environment(**more):
    env = dict(os.environ, DISPLAY='', WINEDEBUG='-all', WINEPREFIX=str(PREFIX),
               WINEDLLOVERRIDES='winemenubuilder.exe=d', TZ='UTC')
    env.update(more)
    return env


def run(command, log, env=None):
    with log.open('wb') as out:     # a file: Wine's services would keep a pipe open for good
        done = subprocess.run([str(c) for c in command], cwd=ROOT, env=env or environment(),
                              stdin=subprocess.DEVNULL, stdout=out, stderr=subprocess.STDOUT, timeout=300)
    text = log.read_bytes().decode('latin1')
    if done.returncode or re.search(r'^\s*(Error|Fatal)', text, re.M):
        raise SystemExit(f'{log.name}: exit {done.returncode}\n{text[-3000:]}')
    return text


def server(env, option):
    """wineserver of WINEPREFIX, which is this folder's: -p keeps it running, -k ends it."""
    assert env['WINEPREFIX'] == str(PREFIX)
    if option == '-k':
        subprocess.run(['wineserver', '-k'], env=env, stderr=subprocess.DEVNULL)
        subprocess.run(['wineserver', '-w'], env=env, stderr=subprocess.DEVNULL, timeout=60)
        return
    subprocess.Popen(['wineserver', option], env=env, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                     stderr=subprocess.DEVNULL, start_new_session=True)
    time.sleep(1)


def check_inputs():
    """The toolchain is the expected one; src/ has no assembler and no data written as raw bytes."""
    for name, digest in TOOLS.items():
        assert hashlib.sha256((BC / name).read_bytes()).hexdigest() == digest, name
    for path in sorted(SRC.iterdir()):
        text = path.read_text('latin1')
        assert not re.search(r'\b(asm|__asm|_asm|__emit__)\b', text), f'{path.name}: assembler'
        assert not re.search(r'(\\x[0-9a-fA-F]{2}){3}', text), f'{path.name}: raw bytes in a string'
        assert not re.search(r'\b(0x[0-9a-fA-F]+[uUlL]*\s*,\s*){2}0x', text), \
            f'{path.name}: raw bytes in a table'


def compile_units():
    include = ['-I' + win(p) for p in (SRC, HEADERS, BC / 'INCLUDE')]
    for name in MODULES:
        run(['wine', BC / 'BIN/BCC32.EXE', *FLAGS, *include,
             '-o' + win(OBJ / f'{name}.OBJ'), win(SRC / f'{name}.CPP')], OBJ / f'{name}.LOG')


def import_libraries():
    """Import libraries of the other Farwest modules, from the DLLs themselves."""
    made = []
    for name in ('fw_qserv', 'fw_msg', 'fw_act'):
        library = OBJ / f'{name}.lib'
        run(['wine', BC / 'BIN/IMPLIB.EXE', win(library), win(COMPANIONS / f'{name}.DLL')],
            OBJ / f'{name}.LOG')
        made.append(library)
    return made


def link():
    for path in OUT.glob('*.*'):
        path.unlink()
    objects = [BC / 'LIB/C0D32.OBJ'] + [OBJ / f'{n}.OBJ' for n in MODULES]
    # The order of the libraries decides the order of the imports.
    libraries = [BC / 'LIB/CW32MTI.LIB', BC / 'LIB/IMPORT32.LIB', SDK / 'wgserver.lib', SDK / 'galgsbl.lib',
                 *import_libraries()]
    dll = OUT / 'fw_ftriv.DLL'          # the name TLINK32 writes in the export table
    response = OUT / 'LINK.RSP'
    response.write_text(' '.join(['-Tpd -ap -c -m -V3.10', *map(win, objects)])
                        + f",{win(dll)},{win(OUT / 'FW_FTRIV.MAP')}," + ' '.join(map(win, libraries)) + '\n')
    server(environment(), '-k')
    fake = environment(LD_PRELOAD=str(FAKETIME), FAKETIME=LINKED.strftime('%Y-%m-%d %H:%M:%S'),
                       FAKETIME_DONT_FAKE_MONOTONIC='1')
    server(fake, '-p')
    try:
        run(['wine', BC / 'BIN/TLINK32.EXE', '@' + win(response)], OUT / 'LINK.LOG', fake)
    finally:
        server(fake, '-k')
    dll.rename(OUT / 'FW_FTRIV.DLL')


def compare():
    ours, ref = (OUT / 'FW_FTRIV.DLL').read_bytes(), REF.read_bytes()
    assert hashlib.sha256(ref).hexdigest() == REFSHA
    print(f'size {len(ours)}  sha256 {hashlib.sha256(ours).hexdigest()}')
    status = subprocess.run(['cmp', '-s', str(OUT / 'FW_FTRIV.DLL'), str(REF)]).returncode
    print(f'cmp -s exit {status}')
    return status


def main():
    check_inputs()
    if sys.argv[1:2] != ['link']:
        server(environment(), '-k')
        for folder in (OBJ, OUT, PREFIX):
            shutil.rmtree(folder, ignore_errors=True)
            folder.mkdir()
        run(['wineboot', '-u'], OUT / 'WINEBOOT.LOG')
        server(environment(), '-p')
        compile_units()
    link()
    return compare()


if __name__ == '__main__':
    sys.exit(main())
