# Farwest Trivia (`FW_FTRIV.DLL`)

Unified MajorBBS / Worldgroup source repository (DOS + NT + support utilities).

## Status Summary

| Field | Value |
|---|---|
| **Module / Game** | Farwest Trivia |
| **DLL / Binary ID(s)** | `FW_FTRIV.DLL` |
| **Version(s)** | MBBS 6.x / Worldgroup 3.x DOS & NT (v3.23a DOS, v5.00 DOS & NT) |
| **DOS Platform** | Yes (BC++ 3.1 / 5.01 NE16) |
| **NT Platform** | Yes (BC++ 5.0 PE32, `nt/build.py` + `nt/BUILD.BAT`) |
| **DOS Byte-Exact** | Tier 1 — Whole-DLL Exact (`cmp -s` exit 0, `104,452` bytes) |
| **NT Byte-Exact** | Tier 1 — Whole-DLL Exact (v5.00 `FW_FTRIV.DLL`, `cmp -s` exit 0, `69,632` bytes) |
| **Humanization** | Full (Paladine-polished) |
| **Source Unification** | Unified `src/` tree with `#ifdef GCWINNT` (`dos/` + `nt/`) |
| **Support Utilities** | None |

## Build & Verification

```bash
RETRO_WORKSPACE=/path/to/workspace python3 build.py                 # build & verify all targets (DOS + NT)
RETRO_WORKSPACE=/path/to/workspace python3 build.py --target dos    # DOS only (or BUILD_TARGET=dos)
RETRO_WORKSPACE=/path/to/workspace python3 build.py --target nt     # NT only  (or BUILD_TARGET=nt)
```

On native DOS/Windows, run `BUILD.BAT` (or `BUILD.BAT DOS` / `BUILD.BAT NT`, or `nt\BUILD.BAT` directly for Borland C++ 5.0 Win32).

Original per-target handoff and recovery notes are preserved in `dos/` and `nt/`. See `RELEASE_NOTES.md` for the Worldgroup 3.x NT drop-in release manifest and sysop installation steps.

## Known Original Bugs & DOS/NT Notes

> Preserved verbatim to maintain byte-exactness (`cmp -s` exit 0) against the original binary.

- **Preserved original bugs / `(sic)` quirks:**
  - `CHECK.C`: /* (sic) Borland pseudo-registers retain the original register lifetime and evaluation order. */
  - `CODEC.C`: /* (sic) Borland pseudo-registers retain the original register lifetime and evaluation order. */
  - `RANDOM.C`: /* (sic) Borland pseudo-registers retain the original register lifetime and evaluation order. */
  - `LOGFILE.C`: /* (sic) BCC branches backward into the existing-file arm after writing a new header; a common tail changes instruction and relocation order
  - `LOGFILE.C`: /* (sic) Empty original branch retains BCC tests and jump layout. */
  - `GAMEBASE.C`: /* (sic) Empty original branch retains BCC tests and jump layout. */
- **Documented match-only forms, quirks & divergences (from original handoff/recovery docs):**
  - *Build:*
    - The DLL is TLINK's output. No script writes to it.
    - The DLL was compared, not run on a Worldgroup server.

## Preservation & Rights Disclaimer

I claim **no ownership, copyright, or rights of any kind** over this software or this reconstructed source code. All rights remain with the original author(s) and rights holder(s).

This full decompilation is shared solely for historical preservation, education, bug fixing, and keeping decades-old software running on modern systems where the original source code is no longer publicly available. With modern LLMs, anyone can already decompile legacy binaries like this on their own—by sharing the finished reconstruction, I hope to save others from repeating the exact same compute-heavy experiments, wasting time, money, and electricity, and driving up power and GPU prices for everyone else.

- **If you are the original rights holder and lost your source code:** You are completely free to take this reconstruction and make it your own.
- **If you are the original rights holder and do not want this code hosted here:** Please contact me and I will gladly remove the reconstructed source code right away. If removed, I will replace it with a deterministic decompiler and script pipeline so that anyone who already owns an original binary can regenerate the code locally without needing an LLM—avoiding the wasted power, money, time, and hardware/energy cost of repeating the work.
