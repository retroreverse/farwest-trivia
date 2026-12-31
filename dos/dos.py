"""Headless DOSBox Staging runner for the whole-DLL build (Borland C++ 5.01, TASM 4.0, TLINK 7.1).

    dos.py <workdir> <batch-file-in-workdir> [timeout]

Mounts  B: Borland C++ 5.01 (BCC, IMPLIB, TLINK 7.1.32.2, headers)   I: TASM 4.0   P: Phar Lap 286 3.12
        S: Worldgroup 3.00 SDK INC
        C: workdir (cwd)
The dynamic core matters: with the interpreting core the compiler runs out of stack on FW_FTGAM.CPP.
No window, no sound (SDL dummy drivers, DISPLAY unset).  Nothing but the batch runs.
"""
import os, subprocess, sys, tempfile
from pathlib import Path

DEDOS = Path(os.environ.get('RETRO_WORKSPACE', '.'))
MOUNTS = {
    'b': DEDOS / 'research/elwynor-rebuilds/ezeglobs/I/BC5',
    'i': DEDOS / 'research/dos-ico/toolchain/BC50',
    'p': DEDOS / 'research/dos-ico/toolchain/PHAR312',
    's': Path.home().joinpath('agent/wgmod/wg312-recovery/older-cd/dos/unpacked/GALSRC/SRC__INCDOS.ZIP/INC'),
}
CONF = "[sdl]\noutput=surface\n[dosbox]\nmemsize=63\n[cpu]\ncore=dynamic\ncpu_cycles=max\n[mixer]\nnosound=true\n"


def run(work, batch, timeout=600):
    work = Path(work).resolve()
    with tempfile.TemporaryDirectory(prefix='dosbox-') as home:         # DOSBox's own files stay out of the workdir
        conf = Path(home) / 'dosbox.conf'
        conf.write_text(CONF)
        env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
        env.pop('DISPLAY', None); env.pop('WAYLAND_DISPLAY', None)
        for kind in ('CONFIG', 'STATE', 'CACHE', 'DATA'):
            q = Path(home) / kind.lower(); q.mkdir(); env['XDG_' + kind + '_HOME'] = str(q)
        args = ['timeout', str(timeout), 'dosbox-staging', '-conf', str(conf), '-noprimaryconf']
        for d, p in MOUNTS.items():
            args += ['-c', f'mount {d} "{p}" -ro']
        args += ['-c', f'mount c "{work}"', '-c', 'c:', '-c', batch, '-c', 'exit']
        return subprocess.run(args, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.STDOUT).returncode


if __name__ == '__main__':
    sys.exit(run(sys.argv[1], sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 600))
