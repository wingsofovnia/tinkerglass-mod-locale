# Patching the stock UI

How the mod changes the running UI: every patch is a pointer swapped in memory, found by name, checked first. No DJI or
system file is modified; the mod keeps only its own files (the choice, exports) in its data folder.

## What is patched

| Library        | Slot                                                                                 | Kind   | Why                                                               |
| -------------- | ------------------------------------------------------------------------------------ | ------ | ----------------------------------------------------------------- |
| `libew_gls.so` | `EwGetVariantOfString`                                                               | PLT    | [the text](ew-strings.md#answering-strings-for-an-added-language) |
| `libew_gls.so` | `EwSetLanguage`                                                                      | PLT    | [the choice at start](language-system.md#remembering-the-choice)  |
| `libew_gls.so` | `DuLanguageLanguageData_OnGetIndex` / `_OnSetIndex`                                  | GOT    | [the rows](language-system.md#a-row-per-added-language)           |
| `libew_gls.so` | `DuLanguageLanguageSelectorDataSource` `Size`, `DisplayNameForIndex`                 | vtable | [the rows](language-system.md#a-row-per-added-language)           |
| `libew_gls.so` | the same two, where the library has PLT slots for them (not on the N3)               | PLT    | a direct call must not reach the original for an added row        |
| `libewrte`     | `EwFntIsGlyphAvailable`, `EwFntGetGlyphMetrics`, `EwFntLoadGlyph`, `EwFntGetKerning` | PLT    | [the letters](fonts.md#drawing-other-letters)                     |

Every slot is checked before any is written: every relocation of a symbol must hold the expected function, in RELRO. If
one does not (another mod's wrapper, other firmware), the mod patches nothing and logs which group failed. If a write
fails later, the slots already written are put back. A partial set could misbehave, e.g. show a picker row whose pick
reaches DJI's code and saves English.

## Finding slots

- **GOT slots** (`got.h`): walk the library's dynamic section from `dl_iterate_phdr`, and match the symbol of each
  `R_AARCH64_JUMP_SLOT` (PLT calls, `DT_JMPREL`) and `R_AARCH64_GLOB_DAT` (function addresses loaded from the GOT).
  `libew_gls.so` keeps its `GLOB_DAT`s in Android's packed `DT_ANDROID_RELA` ("APS2"), not `DT_RELA`. After
  tinkerglass's `device/core/display/doubletap.h`.
- **Vtable slots:** `__vmt_<Class>` + offset.
- **Expected values** come from tinkerglass's `tg_sym_lookup`: `dlsym` first, then the loaded objects' own symbol
  tables.

## Writing

The GOT and the vtables are read-only after load (`BIND_NOW`, `PT_GNU_RELRO`): `mprotect` the page
`PROT_READ | PROT_WRITE`, store, protect it again. No `PROT_EXEC`, so no SELinux `execmod` is needed.

## Timing in tinkerglass

- `libew_gls.so` is `DT_NEEDED` by `dji_glasses`, and `libewrte` by `libew_gls.so`, so both are loaded before any
  preload constructor.
- tinkerglass calls `tg_mod_init` from its loader's constructor, in the UI process only, before EW starts: no string
  fetch or language switch escapes the hooks.
- `EwGetLanguage()` is 0 at that point, so the hooks test it on every call.
