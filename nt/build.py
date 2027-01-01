#!/usr/bin/env python3
"""Build FW_FTRIV.DLL (Farwest Trivia 5.00, Worldgroup 3.x NT) from ../src/.

Usage:
    python3 build.py            clean rebuild, link, and SHA-256 / cmp verification
    python3 build.py link       re-link existing objects in obj/

Uses Borland C++ 5.0 (BCC32, IMPLIB, TLINK32) under Wine in a private .wine prefix.
When libfaketime is available, TLINK32 pins the PE TimeDateStamp to match the
original shipping FW_FTRIV.DLL (1997-12-09 12:27:34 UTC) for byte-exact verification.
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

ROOT = Path(__file__).resolve().parent
SRC = ROOT.parent / 'src'
OBJ = ROOT / 'obj'
OUT = ROOT / 'out'
PREFIX = ROOT / '.wine'

WORKSPACE = Path(os.environ.get('RETRO_WORKSPACE', '.'))
BC5 = Path(os.environ.get('BC5', WORKSPACE / 'research/nt-gsbl/toolchain/BC5'))
WG3_INC = Path(os.environ.get(
    'WG3_INC',
    WORKSPACE / 'reconstructions/lord-nt-decomp/vendor/inc',
))
if not WG3_INC.exists():
    WG3_INC = WORKSPACE / 'reconstructions/unified-mbbs-repos/global-chatter/nt/vendor/inc'
WG3_LIB = Path(os.environ.get(
    'WG3_LIB',
    WORKSPACE / 'research/elwynor-rebuilds/ezeglobs/build/nt-sdk',
))
COMPANIONS = Path(os.environ.get(
    'COMPANIONS',
    WORKSPACE.parent / 'wgmod/wg312-recovery/registration-reconciliation/extra-nt/fwtriv/unpacked',
))
FAKETIME = Path(os.environ.get(
    'FAKETIME_LIB',
    WORKSPACE / 'research/elwynor-rebuilds/ezedmpst/classic/EZEDMPST/libfaketime.so.1',
))
REF_DLL = Path(os.environ.get(
    'REF_DLL',
    WORKSPACE / 'reconstructions/farwest-trivia-decomp/build/whole-dll-500-nt/ref/FW_FTRIV.DLL',
))
if not REF_DLL.exists() and (COMPANIONS / 'fw_ftriv.DLL').exists():
    REF_DLL = COMPANIONS / 'fw_ftriv.DLL'

REF_SHA256 = 'bef4cccb3eba953a5d797192884eb2d24efdd95cdef27645512efbbb56f3966b'
LINKED = datetime.datetime(1997, 12, 9, 12, 27, 34)

TOOLS = {  # Borland C++ 5.0 (8 August 1996)
    'BIN/BCC32.EXE': '34a8deaee43b94d2c2ef7919f59fb1161d64b8d9d36309f0f9bf9135b9c97370',
    'BIN/TLINK32.EXE': '03d8266d0440887f3e5051d41f0a0153813cf73a308ae196e7b98ec035bf5a42',
    'LIB/C0D32.OBJ': '3626425f2b6d1b1aade696f555d6657e91bac6e3437992b748e29920e6f057d5',
    'LIB/CW32MTI.LIB': '11b4d505c65a933bb19cf6596462419be61cf96f8db04c925c15d05f1cadf972',
    'LIB/IMPORT32.LIB': '56cae9cce5fb49f6ba2b4fb24e0a2f9f14614118d715c5e09dd5410e33c09546',
}

FLAGS = ['-c', '-w-', '-3', '-a4', '-WM', '-D_RTLDLL', '-d', '-K', '-k-', '-DGCWINNT']
MODULES = [
    'FW_FTCFG', 'FW_FTSTS', 'FW_FTUTL', 'FW_FTHGH', 'FW_TPREF', 'FW_FTGAM',
    'FW_FTRIV', 'FW_MEM', 'FW_ACODE', 'FW_BTV', 'FW_RND', 'FW_LOG',
    'FW_OUT', 'FW_GAME', 'GTCINFO', 'FW_DEBUG',
]
COMPANION_DLLS = ('fw_qserv', 'fw_msg', 'fw_act')


def win(path: Path) -> str:
    return 'Z:' + str(path.resolve()).replace('/', '\\')


def wine_env(**more) -> dict:
    env = dict(
        os.environ,
        DISPLAY='',
        SDL_VIDEODRIVER='dummy',
        SDL_AUDIODRIVER='dummy',
        WINEDEBUG='-all',
        WINEDLLOVERRIDES='winemenubuilder.exe=d;winedbg.exe=d',
        WINEPREFIX=str(PREFIX),
        TZ='UTC',
    )
    env.update(more)
    return env


def run_wine(cmd, log_path: Path, env=None, cwd: Path = ROOT) -> str:
    with log_path.open('wb') as out:
        proc = subprocess.run(
            ['timeout', '60'] + [str(c) for c in cmd],
            cwd=cwd,
            env=env or wine_env(),
            stdin=subprocess.DEVNULL,
            stdout=out,
            stderr=subprocess.STDOUT,
            timeout=90,
        )
    text = log_path.read_bytes().decode('latin1', errors='replace')
    if proc.returncode != 0 or re.search(r'^\s*(Error|Fatal)\b', text, re.M):
        raise SystemExit(f'{log_path.name}: exit {proc.returncode}\n{text[-3000:]}')
    return text


def wineserver(env: dict, option: str):
    assert env['WINEPREFIX'] == str(PREFIX)
    if option == '-k':
        subprocess.run(['wineserver', '-k'], env=env, stderr=subprocess.DEVNULL)
        subprocess.run(['wineserver', '-w'], env=env, stderr=subprocess.DEVNULL, timeout=60)
        return
    subprocess.Popen(
        ['wineserver', option],
        env=env,
        stdin=subprocess.DEVNULL,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
        start_new_session=True,
    )
    time.sleep(1)


def check_inputs():
    for name, digest in TOOLS.items():
        tool = BC5 / name
        assert tool.exists(), f'Missing toolchain file: {tool}'
        assert hashlib.sha256(tool.read_bytes()).hexdigest() == digest, f'Unexpected SHA-256: {name}'


def ensure_prefix():
    PREFIX.mkdir(parents=True, exist_ok=True)
    if not (PREFIX / 'system.reg').exists():
        OUT.mkdir(parents=True, exist_ok=True)
        run_wine(['wineboot', '-u'], OUT / 'WINEBOOT.LOG')


def compile_units():
    OBJ.mkdir(parents=True, exist_ok=True)
    include = ['-I' + win(p) for p in (SRC, WG3_INC, BC5 / 'INCLUDE')]
    for name in MODULES:
        run_wine(
            ['wine', BC5 / 'BIN/BCC32.EXE', *FLAGS, *include,
             '-o' + win(OBJ / f'{name}.OBJ'), win(SRC / f'{name}.CPP')],
            OBJ / f'{name}.LOG',
        )


def import_libraries():
    made = []
    for name in COMPANION_DLLS:
        src_dll = COMPANIONS / f'{name}.DLL'
        if not src_dll.exists():
            src_dll = COMPANIONS / f'{name.upper()}.DLL'
        assert src_dll.exists(), f'Missing companion DLL for IMPLIB: {src_dll}'
        library = OBJ / f'{name}.lib'
        run_wine(
            ['wine', BC5 / 'BIN/IMPLIB.EXE', win(library), win(src_dll)],
            OBJ / f'{name}.LOG',
        )
        made.append(library)
    return made


def link():
    OUT.mkdir(parents=True, exist_ok=True)
    for path in OUT.glob('*'):
        if path.is_file():
            path.unlink()
    objects = [BC5 / 'LIB/C0D32.OBJ'] + [OBJ / f'{n}.OBJ' for n in MODULES]
    libraries = [
        BC5 / 'LIB/CW32MTI.LIB',
        BC5 / 'LIB/IMPORT32.LIB',
        WG3_LIB / 'wgserver.lib',
        WG3_LIB / 'galgsbl.lib',
        *import_libraries(),
    ]
    dll = OUT / 'fw_ftriv.DLL'  # TLINK32 writes output filename into PE export table
    response = OUT / 'LINK.RSP'
    response.write_text(
        ' '.join(['-Tpd -ap -c -m -V3.10', *map(win, objects)])
        + f",{win(dll)},{win(OUT / 'FW_FTRIV.MAP')},"
        + ' '.join(map(win, libraries)) + '\n'
    )

    wineserver(wine_env(), '-k')
    if FAKETIME.exists():
        env = wine_env(
            LD_PRELOAD=str(FAKETIME),
            FAKETIME=LINKED.strftime('%Y-%m-%d %H:%M:%S'),
            FAKETIME_DONT_FAKE_MONOTONIC='1',
        )
    else:
        env = wine_env()
    wineserver(env, '-p')
    try:
        run_wine(['wine', BC5 / 'BIN/TLINK32.EXE', '@' + win(response)], OUT / 'LINK.LOG', env=env)
    finally:
        wineserver(env, '-k')
    dll.rename(OUT / 'FW_FTRIV.DLL')


def verify() -> int:
    dll = OUT / 'FW_FTRIV.DLL'
    if not dll.exists():
        raise SystemExit(f'Expected output DLL not found: {dll}')
    ours = dll.read_bytes()
    digest = hashlib.sha256(ours).hexdigest()
    print(f'BUILT NT DLL: {dll} ({len(ours)} bytes, sha256={digest})')
    if REF_DLL.exists():
        ref_bytes = REF_DLL.read_bytes()
        assert hashlib.sha256(ref_bytes).hexdigest() == REF_SHA256, f'Unexpected ref SHA256: {REF_DLL}'
        rc = subprocess.run(['cmp', '-s', str(dll), str(REF_DLL)]).returncode
        print(f'cmp -s exit {rc}')
        return rc
    if FAKETIME.exists():
        if digest != REF_SHA256:
            print(f'ERROR: SHA-256 mismatch (expected {REF_SHA256})', file=sys.stderr)
            return 1
        print('SHA-256 matches original FW_FTRIV.DLL (byte-exact)')
    return 0


def main() -> int:
    check_inputs()
    ensure_prefix()
    if sys.argv[1:2] != ['link']:
        wineserver(wine_env(), '-k')
        shutil.rmtree(OBJ, ignore_errors=True)
        OBJ.mkdir(parents=True, exist_ok=True)
        wineserver(wine_env(), '-p')
        try:
            compile_units()
            link()
        finally:
            wineserver(wine_env(), '-k')
    else:
        link()
    return verify()


if __name__ == '__main__':
    sys.exit(main())
