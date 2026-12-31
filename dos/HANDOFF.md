# Farwest Trivia 3.23a whole-DLL reconstruction

The generator-driven reconstruction links byte-identically: **65,206 bytes**, SHA-256
`6b2addf3099e2f2012d94709d04ca688b4a16491047ac9d279478be59c29e197`.
No commits or pushes were made. All project changes are inside `build/whole-dll`.

## Readability results

| Check | Before | After |
|---|---:|---:|
| Placeholder occurrences in the 32 generated translation units | 2,397 | 0 |
| Distinct placeholder spellings | 466 | 0 |
| C `goto` statements | 13 | 8 |
| Functions with purpose and matching `Original address:` block | 0 | 199 |
| Struct member offset annotations | 0 | 808 |

Counts cover source-text identifier spellings, including alias typedefs and comments.
`baseline.json` retains the original inventory. Its unfiltered total is 2,401 occurrences /
469 spellings; the four occurrences of the authentic `unknown_name`, `unknown_source` and
`unknown_topic` names are excluded above. Those names are retained. Intermediate normalized
shards and their common header are also checked for placeholders. The original estimate of
about 34 gotos did not describe the actual starting whole-DLL sources, which had 13.

The five eliminated jumps are the return tail in `log_append`, the switch exit in `game_resume`,
the command tail in `game_handle_input`, and the two destruction tails in `module_shutdown`.
One-trip `do` blocks preserve BCC's shared exit branches without introducing state variables.

Every retained jump has an inline `(sic)` explanation:

- `game_vote_next`: branches back into the earlier shared waiting-message calls.
- `game_find_user_score`, `command_lookup_name`: enter the other arm's shared error display.
  Factoring the display removed four bytes; one-trip factoring removed two. Both changed the DLL.
- `log_append`: branches back into the append body after writing a new-file header.
- `module_start_services`: shares the error logger inside the second mail-API lookup arm.
- `module_input` (three): crosses state switches to share the final failure arm's flag clear,
  transfer reset and return sequence.

Removing the command-tail jump without an enclosing block shortened the function by two bytes.
Removing the two immediate destruction jumps shortened shutdown by four bytes. Replacing the
logger's jump directly with `return result` kept its size but changed register/control-flow bytes.
The selected structured forms preserve the complete original image instead.

## Reproduce and verify

From this directory:

```sh
python3 -m unittest test_polish -v
python3 audit.py --verify
```

The second command deletes generated C/header/object/assembly/library/configuration/definition/
map/DLL outputs and normalized shard outputs, then executes these exact checks with checked
exit statuses:

```sh
python3 build.py
python3 compare.py --functions
python3 relocorder.py
cmp -s /home/retroreverse/agent/wgmod/wg312-recovery/registration-reconciliation/remaining/FW_FTRIV/FW_FTRIV.DLL FW_FTRIV.DLL
```

Results: all commands exit 0; 199/199 functions match at their original addresses; all 16 NE
segments have zero differences; relocation sets and record order match. `audit.py` checks all
199 comment addresses against the generated function map, every generated record's member
annotation count, all eight goto explanations, precisely four authentic inline-asm routines,
zero placeholders, zero `__emit__`, zero raw hexadecimal byte runs and the pinned complete-file
size/hash/content. `verification.log` records the clean verification run. `python3 audit.py`
rechecks the existing outputs. Four unit tests check SDK offsets, token preservation, literal-safe renaming and
control-flow generation after import-type renaming.

## Pipeline and boundaries

- `normalize.py` reads the verified `../../src` shards, applies `records.py`, and regenerates
  `shards/` and its symbol maps. It applies the symbol manifest to both source and metadata.
- `records.py` replaces partial records with complete typed views. Its output passes through
  the offset annotator, including the intermediate common header.
- `gen/` assembles the normalized functions into original object order and emits typed data.
- `polish.py`, called by `prepare.py`, applies the verified control-flow forms, per-function
  comments, field offsets and remaining data/type-view renames. It updates the function map
  and linker definition consistently. The definition file retains DOS CRLF line endings.
- `symbols.json` records descriptive function/data names and purposes. Function names are
  inferred from behavior; data names use typed shard aliases and public diagnostic text.
  They are descriptive reconstructions, not claims about original source spelling. The read-only
  companion MSG cross-check found all seven sampled public option names (prompt, category,
  ranking limit, clearing schedule/weekday and both delays). An additional 88 address/ordinal
  type-view names were replaced, and the audit rejects their return. Names
  leave room for type-view suffixes within BCC's 32-character significant-name limit.
- `build.py` always prepares before compiling unless explicitly given `--no-prepare`.
  Generated `.C` files are not hand-maintained. No linked image is patched.

The linker still uses 15 original object boundaries, the original virtual-table placement,
Phar Lap startup and exit records, and the existing toolchain. Data generation remains typed:
4,972 bytes; 221 strings, 5 scalars, 8 pointers, 4 pointer tables, 2 structures and 3 zero runs;
zero opaque bytes. No reference DLL, toolchain, upstream source or BYO asset was modified.

## Authentic inline assembly and quirks

| Function | Original address | Unit | Why retained |
|---|---|---|---|
| `random_init_clock` | 01:0CF2 | RANDOM.C | DOS clock and 386 registers; original TASM relocation order |
| `random_next` | 01:0D68 | RANDOM.C | 386 arithmetic; original TASM relocation order |
| `dos_file_exists` | 01:0E11 | LOGFILE.C | original BCC opcode choice and segment registers |
| `string_copy_zero_fill` | 01:0E33 | LOGFILE.C | original BCC opcode choice and segment registers |

These remain inline `asm` in C, with the original instructions intact and explicit purpose
comments. RANDOM.C still compiles through BCC `-mh -S` then TASM; LOGFILE.C uses BCC's assembler.
Borland pseudo-register uses and empty original branches carry `(sic)` comments explaining
why they remain. No private registration values are included in this documentation or manifest.

## Pruning

Removed `compare.json`, an unused stale comparison snapshot, and `polish-build.log`, the
transient trial-build log. Retained `fdiff.py` (optional diagnosis), the generator, build and
comparison scripts, and DOSBox's working directories. `baseline.json` is intentional audit
evidence, and `verification.log` is the current verification result.
