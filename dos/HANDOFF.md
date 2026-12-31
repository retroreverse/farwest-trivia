# farwest-trivia-decomp / build/whole-dll-500-dos: HANDOFF (2026-12-22)

**Status: COMPLETE. `FW_FTRIV.DLL` 5.00 (Worldgroup 3 DOS) links byte-identical from C++ source.**

| | |
|---|---|
| Built file | `build/whole-dll-500-dos/FW_FTRIV.DLL`, 104,452 bytes |
| SHA-256, built and original | `e213027da79546c7c5d8d46ce18b7e90c6cd0c48b9cb62615615a7af546dfcd2` |
| `cmp -s FW_FTRIV.DLL orig/FW_FTRIV.DLL` | exit 0 |

Original: `FW_FTRIV.DLL` in `FWTRIV.ZIP` in `Farwest Trivia - FW FTRIV 5.00 DOS.zip` (path in `prepare.py`, hash checked).

## Build

    cd reconstructions/farwest-trivia-decomp/build/whole-dll-500-dos
    python3 build.py            # about 10 s; exit 0 only if the DLL is identical

`build.py` deletes every generated file, stages the vendor files (`prepare.py`), then compiles, links and
compares under headless DOSBox Staging (`dos.py`). Kept by hand: `*.CPP`, `FW.H`, the three scripts, this file.

## Toolchain

| Step | Tool |
|---|---|
| Compiler | Borland C++ 5.01, 16-bit, as real C++ (exceptions and run-time type records on) |
| Flags | the Worldgroup 3.00 SDK's `GCRULES.MAK` for DOS, **without `-P-c`**: `-2 -DGCDOS -DGCDOSP -DPACSOFT -d -DTSC_C -mh! -h -Tt -K -c -Ob -Oe -Os -k- -Ol -Op -g0` |
| Linker | TLINK 7.1.32.2, `/m /n /s /Twd`, the SDK's `NODEF.DEF` |
| Start-up | `C0WGDLL.OBJ`, the workspace's reconstructed Worldgroup start-up (TASM 4.0; object hash checked) |
| Libraries | Phar Lap `PHAPI.LIB`; import libraries for `WGSERVER`, `GALGSBL` (SDK `.DEF`) and `FW_QSERV`, `FW_MSG`, `FW_ACT` (`.DEF` written from the export tables of the vendor's own DLLs) |
| Messages | `WGSMSX.EXE` makes `FWMSG.H` from the vendor's `FW_FTRIV.MSG` |

DOSBox must use the **dynamic core and 63 MB**. With the interpreting core and 32 MB, BCC stopped with an
internal compiler error in `FW_FTGAM.CPP`.

## What changed from 3.23a to 5.00

The 3.23a build (`build/whole-dll/`) was a guide to behaviour only. The object code is not shared, so
5.00 is new source, written from the 5.00 binary.

| | 3.23a | 5.00 |
|---|---|---|
| Host | `MAJORBBS` | `WGSERVER` (Worldgroup 3) |
| Compiler, linker | Borland C++ 3.1, TLINK 5.1 | Borland C++ 5.01, TLINK 7.1 |
| File, NE segments | 65,206 bytes, 16 | 104,452 bytes, 19 |
| Code | 36,100 bytes | 60,660 bytes |
| Exports | `INIT__FTRIV` @1, `RELOAD` @2, flag calls @3-8 | flag calls @1-6, `RELOAD` @7, `INIT__FW_FTRIV` @8 |
| Client/server | none of these requests in its strings | an agent, `FW_FTRIV`: `ENTER`, `EXIT`, `GENSET`, `GETMSG`, `SNDTXT`, `SETMSG`, `SYS_PROF` for the talker; `CHKANS`, `CURRENT_Q`, `USER_LIST`, `HGH_SCORE` and others for the game |
| Output to other users | text | text to terminals and packets to clients (`FW_Out`) |
| Statistics | no such file | `FW_FTSts`, kept in `FW_FTSTS.STS` |
| Forum lookup | `_FINDSIG` in `GALME.DLL` | `_GETFID` in `GALME` |
| Random numbers | own 32-bit generator, inline assembly | `srand`, `rand` |
| Assembly in game code | 4 routines | **none** |

## Verification

- Full rebuild with the output emptied first: `cmp -s` exit 0, hash as above.
- Same result from a new directory holding only the hand-kept files.
- All 19 segments, the name and entry tables, and the order of every relocation record are equal: this
  follows from the identical file.
- No `asm`, `__emit__` or pseudo-registers in `*.CPP` or `FW.H`. No runs of hex or octal bytes: data is
  strings, tables and structures. The single `\x1b` escapes are ANSI colour codes in text.
- The DLL is TLINK's output. No script writes to it.
- The DLL was compared, not run on a Worldgroup server.

## Source units, in link order

`FW_CFG` options; `FW_FTSTS` statistics; `FW_TEXT` text helpers; `FW_FTHGH` scores file; `FW_XPREF` users'
messages; `FW_FTGAM` the game; `FW_FTRIV` module, talker, client/server agent, exports; `FW_ALLOC` one
unused allocator; `FW_ACODE` activation code; `FW_BTV` Btrieve file class; `FW_RND` random numbers; `FW_LOG`
support log; `FW_OUT` output to users; `FW_GAME` empty base game; `GTCINFO` user record.

## Which names are the vendor's

- **From the binary**: class names (`FW_FTGam`, `FW_FTHgh`, `Level3`, `GTCInfo`, ...), export and companion
  import names, message names, and the source names `fw_ftgam.cpp`, `fw_ftriv.cpp`, `fw_ftsts.cpp`.
- **Descriptions**: all other function, member and unit names. The byte comparison proves offsets and
  sizes, not meanings.

## Details a later editor could break

- `#line` in `FW_FTGAM.CPP`, `FW_FTRIV.CPP` and `FW_FTSTS.CPP` gives the vendor's path. Where a message
  prints `__LINE__`, the line number is part of the code.
- The prototypes at the top of `FW_FTRIV.CPP` set the export ordinals.
- `FW_FTHgh` and `FW_TPref` derive privately from `FW_Btv`; it shows in the type records.
- `FW_ALLOC` must stay a separate object: only the order of relocation records shows it.
- `char far comment` in `FW_FTSTS.CPP` is unused and is NE segment 8.
- Vendor oddity kept: `clientTalk()` tests `if (keys.talkKey)`, the address of an array, so it is always
  true. The key was probably meant to be checked there.

## Do not publish

`orig/`, `FWMSG.MSG`, `WGSMSX.EXE`, `PHAPI.LIB`, `NODEF.DEF`, and the `.DEF`/`.LIB` files come from the vendors.
`build.py` stages them again.

Not committed. Nothing outside this directory was changed; `src/`, `build/whole-dll/` and the archives were only read.
