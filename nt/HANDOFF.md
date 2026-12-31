# Farwest Trivia 5.00 for Worldgroup NT (FW_FTRIV.DLL): handoff

Status: **complete, byte-identical** (clean rebuild checked 2026-12-22).

## Build

```
cd reconstructions/farwest-trivia-decomp/build/whole-dll-500-nt
python3 -I tools/build.py        # deletes obj/, out/ and wineprefix/, compiles, links, compares
python3 -I tools/build.py link   # links the objects of the last build again
```

## Result

| | |
|---|---|
| Reference | `FW_FTRIV.DLL` in `Farwest Trivia - FW FTRIV 5.00 NT.zip`, copied to `ref/` |
| Built | `out/FW_FTRIV.DLL`, 69,632 bytes |
| SHA-256 (both) | `bef4cccb3eba953a5d797192884eb2d24efdd95cdef27645512efbbb56f3966b` |
| `cmp -s` | exit 0 |

Only the file was compared. The rebuilt DLL was not run under a Worldgroup server.

## Toolchain

- Borland C++ 5.0 of 8 August 1996, `research/nt-gsbl/toolchain/BC5`; `build.py` checks the SHA-256 of
  BCC32, TLINK32, C0D32.OBJ, CW32MTI.LIB and IMPORT32.LIB. The sources are C++.
- `BCC32 -c -w- -3 -a4 -WM -D_RTLDLL -d -K -k- -DGCWINNT`: no optimisation switch, run-time library in
  `cw3220mt.DLL`, exceptions and RTTI left on (the default).
- `TLINK32 -Tpd -ap -c -m -V3.10` (1.6.72.0). The library order decides the order of the imports:
  CW32MTI, IMPORT32, wgserver, galgsbl, fw_qserv, fw_msg, fw_act. With CW32MTI and IMPORT32 of the `BC50` folder
  (February 1996) the link does not match.
- Worldgroup headers: `lord-nt-decomp/vendor/inc`. `wgserver.lib`, `galgsbl.lib`:
  `research/elwynor-rebuilds/ezeglobs/build/nt-sdk`. IMPLIB makes the import libraries of the three other Farwest
  modules from their DLLs (`wgmod/.../extra-nt/fwtriv/unpacked`).
- The PE header holds a DOS date and time, 0x63712389 = 1997-12-09 12:27:34. TLINK32 writes it itself, under
  `libfaketime`.
- TLINK32 writes the name of its output file in the export table, so the output is linked as `fw_ftriv.DLL` and the
  file is then renamed. Nothing is changed in it after the link.
- `WINEPREFIX` is always `wineprefix/` in this folder, with `WINEDLLOVERRIDES=winemenubuilder.exe=d`; every
  `wineserver -k` runs with that prefix.
- Wine prints "Unhandled division by zero" when a Borland tool starts. The tools still exit 0.

## Source

`src/` holds 16 modules, in link order: FW_FTCFG, FW_FTSTS, FW_FTUTL, FW_FTHGH, FW_TPREF, FW_FTGAM, FW_FTRIV, FW_MEM,
FW_ACODE, FW_BTV, FW_RND, FW_LOG, FW_OUT, FW_GAME, GTCINFO, FW_DEBUG.

- No assembler. All data is typed C++; `build.py` stops on assembler and on three raw hex bytes in a row.
- `FTMSG.H` (message numbers) is made from `ref/FW_FTRIV.MSG` by `tools/genmsg.py`.
- The names of the classes come from the RTTI in the DLL, the names of three source files from `__FILE__`, and several
  function names from log messages. The other names were chosen from what the code does.
- `FW_MEM.CPP` is one function around `alcmem()` that nothing calls. Its name, `fwalloc`, is a guess; an `operator new[]`
  would give the same code.
- The exports have the ordinals of the reference because `FW_FTRIV.H` declares the six services before `reload` and
  `init`. There is no DEF file.

## From 3.23a (DOS) to 5.00 (NT)

Compared: `build/whole-dll/` (sources and strings of the 3.23a DLL) with this DLL.

- **Platform.** 16-bit NE for The Major BBS (Borland C++ 3.1) became a Win32 PE for WGSERVER.EXE. The data
  files are used through the `dfa...` calls. The product is now "Farwest Trivia WG30NT", version 5.00, copyright
  1992-1997; the product code for activation is `FWDPI3NT`.
- **Client/server.** 5.00 registers an agent, `FW_FTRIV`. It answers read requests (ENTER, EXIT, GENSET, GETMSG, SETUP,
  ABOUT, CAT_LIST, HGH_SCORE, ...) and write requests (SNDTXT, CHKANS, CHGCAT, Q_ERROR, SETMSG, SYS_PROF, ...), and
  sends `new_q` and `new_hint` to the clients. FW_OUT has a `_cs` version of its calls for these players. The 3.23a
  DLL has none of these request names.
- **Statistics.** New: class `FW_FTSts`, kept in the text file `FW_FTSTS.STS`, and `SYS STATS`.
- **Triv-Op.** New: the `TOP` commands and their audit text "Triv-Op Next command used!".
- **Other DLLs.** `_getfid` is found with LoadLibrary and GetProcAddress on GALME. The search for `_FINDSIG` in
  GALMSG is gone.
- **Demo text.** The number of questions in the full version changed from 66,000 to 75,000.

## Tools

| File | Use |
|---|---|
| `tools/build.py` | build and comparison |
| `tools/diffobj.py MODULE` | one object against its place in the reference, with every fixup decoded |
| `tools/pediff.py` | differences between the two DLLs per section (none now) |
| `tools/refdis.py`, `tools/peek.py`, `tools/omf.py` | listing of the reference, data viewer, OMF reader |
| `tools/genmsg.py` | makes `src/FTMSG.H` |

Not changed: anything outside this folder. Nothing was committed.
