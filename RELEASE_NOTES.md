# Release Notes — Farwest Trivia (`FW_FTRIV.DLL` v5.00) — Worldgroup 3.x NT Release

## What's Fixed / New in This Release

- **Worldgroup 3.x NT Build Entry Points Wired:** Added portable `nt/build.py` (with `RETRO_WORKSPACE` env var support, `timeout 60` Wine guards, and private `.wine` prefix) and native Windows `nt/BUILD.BAT`, wired into top-level `build.py --target nt` and `BUILD.BAT NT`.
- **Unified `#ifdef GCWINNT` Source Tree Verified Byte-Exact:** Fixed a `#line 1885` directive placement inside `#ifdef GCWINNT` in `src/FW_FTGAM.CPP` so the unified `src/` tree compiles directly to a byte-identical `FW_FTRIV.DLL` (69,632 bytes, SHA-256 `bef4cccb3eba953a5d797192884eb2d24efdd95cdef27645512efbbb56f3966b`, `cmp -s` exit 0 against the original shipping v5.00 NT binary).
- **Exports Verified:** Exports `_FW_ftriv_forget` (@1), `_FW_ftriv_remember` (@2), `_FW_ftriv_forgotten` (@3), `_FW_ftriv_ignore` (@4), `_FW_ftriv_notice` (@5), `_FW_ftriv_ignored` (@6), `_reload__fw_ftriv` (@7), `_init__fw_ftriv` (@8), and `__DebuggerHookData` (@9).
- **Freshly Compiled Message Catalog:** Built `FW_FTRIV.MCV` (22,421 bytes, SHA-256 `fa973b650c8e19edc07cdda363a2d3a7fe50f4d01f4bc2a6a0449cdeb57a2ce7`) from the original `FW_FTRIV.MSG` using `WGSMSX.EXE`.
- **DOS Build Preserved:** `python3 build.py --target dos` continues to rebuild `FW_FTRIV.DLL` v5.00 DOS (104,452 bytes, SHA-256 `e213027da79546c7c5d8d46ce18b7e90c6cd0c48b9cb62615615a7af546dfcd2`) byte-identically (`cmp -s` exit 0).

## DOS vs NT Behavioral & Compatibility Notes

- **Btrieve / DFA Records:** On Worldgroup 3.x NT, data files are accessed through the Worldgroup 3.x `dfa*` API (`FW_FTHGH.DAT`, `FW_FTUSR.DAT`). The included `GCVIRDAT/FW_FTHGH.VIR` and `GCVIRDAT/FW_FTUSR.VIR` templates (plus `WGSDFCVT/*.CVT`) are the original NT database definitions matching the 32-bit record layout.
- **256-Line+ Safety & Host APIs:** Uses `usroff()` / `uacoff()` and dynamic `LoadLibrary` / `GetProcAddress` lookup of `_getfid` in `GALME` for forum error reporting.
- **Companion Modules Required:** Per `FW_FTRIV.MDF`, Farwest Trivia requires the Farwest companion modules `FW_ACT` (`fw_act.DLL`), `FW_QSERV` (`fw_qserv.DLL`), and `fw_msg.DLL` installed in your Worldgroup 3.x NT server directory.
- **Client/Server & Statistics:** Includes the v5.00 `FW_FTRIV` client/server agent, `FW_FTSts` statistics (`FW_FTSTS.STS`, `SYS STATS`), and Triv-Op (`TOP`) commands.

## Built-vs-Copied Asset Manifest (`farwest-trivia-nt-port-nt.zip`)

### Built from Source
| File | Size (bytes) | Origin |
|---|---:|---|
| `FW_FTRIV.DLL` | 69,632 | Freshly compiled from `src/` (Borland C++ 5.0 `BCC32` + `IMPLIB` + `TLINK32`, byte-exact `cmp -s` exit 0) |
| `FW_FTRIV.MCV` | 22,421 | Freshly compiled from `FW_FTRIV.MSG` via `WGSMSX.EXE` |

### Copied Unaltered from Original `Farwest Trivia - FW FTRIV 5.00 NT.zip` (`FWTRIV.Z`)
| File | Size (bytes) | Purpose |
|---|---:|---|
| `FW_FTRIV.MDF` | 685 | Worldgroup module definition file |
| `FW_FTRIV.MSG` | 45,993 | Message & configuration catalog source |
| `FW_FTRIV.RLN` | 3,749 | Original Farwest Trivia v5.00 release notes |
| `FW_FTSYS.DOC` | 6,572 | Original sysop documentation |
| `FW_FTUSR.DOC` | 3,238 | Original online user manual (`Online user manual:` in `FW_FTRIV.MDF`) |
| `GCVIRDAT/FW_FTHGH.VIR` | 18,432 | Virgin NT Btrieve high-scores database template |
| `GCVIRDAT/FW_FTUSR.VIR` | 7,168 | Virgin NT Btrieve player database template |
| `WGSDFCVT/FW_FTHGH.CVT` | 498 | Worldgroup data file conversion spec (`FW_FTHGH`) |
| `WGSDFCVT/FW_FTUSR.CVT` | 599 | Worldgroup data file conversion spec (`FW_FTUSR`) |
| `WGSICONS/FW_FTRIV.ICO` | 790 | Default client icon (`Default Icon:` in `FW_FTRIV.MDF`) |

### Documentation
| File | Purpose |
|---|---|
| `RELEASE_NOTES.md` | This changelog, compatibility notes, manifest, and install guide |

## Sysop Installation

1. Back up any existing `FW_FTRIV.*` files in your Worldgroup 3.x NT server directory.
2. Ensure the Farwest companion modules (`FW_ACT`, `FW_QSERV`, `FW_MSG`) are installed in your Worldgroup 3.x NT server directory.
3. Unzip `farwest-trivia-nt-port-nt.zip` into your Worldgroup 3.x NT server directory (preserving `GCVIRDAT/`, `WGSDFCVT/`, and `WGSICONS/` subdirectories; do not overwrite existing `.DAT` files when upgrading an active installation).
4. Run Worldgroup Configuration (`WGSETUP` / `CNF`) to verify module options and registration settings, add Farwest Trivia to your menu tree, and restart the BBS.
5. To reproduce the original DOS (`FW_FTRIV.DLL` v5.00) or NT (`FW_FTRIV.DLL` v5.00) shipping binaries from source, run `RETRO_WORKSPACE=/path/to/workspace python3 build.py --target dos` or `python3 build.py --target nt`.
