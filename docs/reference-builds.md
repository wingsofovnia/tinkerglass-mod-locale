# Reference builds

Facts that change from build to build. Addresses are relative to the library's load base (as `llvm-nm` prints them, not
file offsets). Add a section per model and firmware as they are examined.

## DJI Goggles N3 (`zv300`), firmware 01.00.0900

Android build `e3t_zv300-userdebug 9 PD1A.180720.031 29024 test-keys`.

### Libraries

| Library                                    |          Size | MD5                                |
| ------------------------------------------ | ------------: | ---------------------------------- |
| `/system/lib64/libew_gls.so`               | 103,984,504 B | `7d3cbbefcdeddc8863127bf3b2bfac67` |
| `/system/lib64/libewrte_gfx_soft.11.00.so` |     307,072 B | `a5a8cb4a5e03cc93ca111115256bc5f0` |

- `libew_gls.so` `NEEDED`: `libewrte_gfx_soft.11.00.so`, `libewplatform_unity.so`, `libduml_*`, `libjpeg`,
  `libimageloader`, `libcutils`, `liblog`, `libc++`, `libc`, `libm`, `libdl`.
- Flags: `BIND_NOW`, `NOW`.
- Also present but not loaded by the UI: `libewrte_gfx_soft.9.30.so`, `libewrte_gfx_soft_ttfe.11.00.so`.

### `libew_gls.so` layout

| Segment / section                                                                       | Address   | File offset | Size           |
| --------------------------------------------------------------------------------------- | --------- | ----------- | -------------- |
| `LOAD` R (`.rodata` …)                                                                  | 0x0       | 0x0         | 0x5dd863c      |
| `LOAD` R E (`.text`, `.plt`)                                                            | 0x5dd9640 | 0x5dd8640   | 0x3ab0f0       |
| `LOAD` RW = `GNU_RELRO` (`.fini_array`, `.data.rel.ro`, `.dynamic`, `.got`, `.got.plt`) | 0x6185730 | 0x6183730   | 0x1a2e80       |
| `LOAD` RW (`.data`, `.bss`)                                                             | 0x63295b0 | 0x63265b0   | 0x104 / 0x3fd9 |
| `.rodata`                                                                               | 0x379280  |             | 0x5961bfc      |
| `.data.rel.ro`                                                                          | 0x6185738 |             | 0x17b738       |
| `.got`                                                                                  | 0x63010b0 |             | 0x19f50        |
| `.got.plt`                                                                              | 0x631b000 |             | 0xd5b0         |

At run time the RELRO range was a private `r--p` mapping of file offset 0x6183000.

### Language tables (`.rodata`)

| Table                     | Address   | Shape    |
| ------------------------- | --------- | -------- |
| T1 UI index → EW language | 0x1db1470 | 11 × u32 |
| T3 EW language → UI index | 0x1db149c | 14 × u32 |
| T2 EW language → stored   | 0x1db14d4 | 14 × u32 |

Values: [language-system.md](language-system.md).

### Symbols in `libew_gls.so`

| Symbol                                                                       | Address                           | Size |
| ---------------------------------------------------------------------------- | --------------------------------- | ---: |
| `DuLanguageLanguageData__Init`                                               | 0x5fdd030                         |  268 |
| `DuLanguageLanguageData__ReInit`                                             | 0x5fdd140                         |    4 |
| `DuLanguageLanguageData__Done`                                               | 0x5fdd150                         |   16 |
| `DuLanguageLanguageData_OnSetIndex`                                          | 0x5fdd160                         |   24 |
| `DuLanguageLanguageData_OnGetIndex`                                          | 0x5fdd220                         |   64 |
| `DuLanguageLanguageData_updateLanguage`                                      | 0x5fdd180                         |  156 |
| `DuLanguageLanguageData_updateIndex`                                         | 0x5fdd260                         |   64 |
| `DuLanguageLanguageSelectorDataSource__Init` / `__ReInit` / `__Done`         | 0x5fdd300 / 0x5fdd330 / 0x5fdd340 |      |
| `DuLanguageLanguageSelectorDataSource_Size`                                  | 0x5fdd350                         |    8 |
| `DuLanguageLanguageSelectorDataSource_DisplayNameForIndex`                   | 0x5fdd360                         |  152 |
| `DuLanguageLanguageSelectionMenuDataSource_Size` / `_At` (first-boot dialog) | 0x5fdde50 / 0x5fdde60             |      |
| `MxBindableMenuItemSelectorDataSource__Size`                                 | 0x60fec50                         |   12 |
| `DeviceUserSettingsLanguageValue_Push`                                       | 0x5e93fe0                         |  372 |
| `__vmt_DuLanguageLanguageData`                                               | 0x61cb470                         |   96 |
| `__vmt_DuLanguageLanguageSelectorDataSource`                                 | 0x61cb500                         |  152 |
| `DuLanguagegLanguageData` (auto object)                                      | 0x61cb4d8                         |      |
| `DeviceUserSettingsgLanguage` (auto object)                                  | 0x619dad0                         |      |
| `__vmt_DeviceUserSettingsLanguage`                                           | 0x619da68                         |      |

- Language-name `XStringRes` constants: 0x61cb3b0 + 0x10 × idx, idx 0–10. All share block 0x1db12c0; their offsets are
  0x02, 0x09, 0x10, 0x1a, 0x24, 0x2e, 0x34, 0x3a, 0x45, 0x50, 0x66.
- `updateLanguage` traces with `XStringRes` 0x61cb460; `DisplayNameForIndex` traces with 0x61cb4f0.

### Patched slots in `libew_gls.so`

| Slot                                           | Address               | Kind                        |
| ---------------------------------------------- | --------------------- | --------------------------- |
| `EwGetVariantOfString`                         | 0x63225c0             | `JUMP_SLOT` (`.got.plt`)    |
| `EwSetLanguage`                                | 0x6324b40             | `JUMP_SLOT`                 |
| `DuLanguageLanguageData_OnSetIndex`            | 0x630f350             | `GLOB_DAT` (`.got`), packed |
| `DuLanguageLanguageData_OnGetIndex`            | 0x630f358             | `GLOB_DAT`, packed          |
| Selector vtable `Size` / `DisplayNameForIndex` | 0x61cb558 / 0x61cb560 | `ABS64` (`.data.rel.ro`)    |

Also `JUMP_SLOT`s: `EwGetLanguage` 0x6324b48, `EwLoadString` 0x6320e98, `EwNewStringUtf8` 0x631f1b8,
`DuLanguageLanguageData_updateLanguage` 0x6324b38. *(live)* Each slot held the expected function: none was hooked by
another preload.

Relocations: `DT_JMPREL` for the PLT; everything else in `DT_ANDROID_RELA` at 0x2d6d28, 500,876 B: 111,989 relocations,
13,290 of them `GLOB_DAT`. *(static)*

### Fonts in `libew_gls.so`

- 20 font resources (`dtnf`, 0x48 B each) from 0x61ab3a0.
- Glyph tables: `___DuFontPlainFontSize22` at 0x406db0 (42,384 B), `___DuFontPlainFontSize26FullRange` at 0x4b1874
  (674,528 B). *(static)*

### Symbols in `libewrte_gfx_soft.11.00.so`

| Symbol                 | Address | Size |
| ---------------------- | ------- | ---: |
| `EwReconstructObjects` | 0x17390 |   60 |
| `EwGetVariantOf`       | 0x18530 |  376 |
| `EwGetLanguage`        | 0x186b0 |   16 |
| `EwSetLanguage`        | 0x186c0 |   60 |
| `EwNewStringAnsi`      | 0x1de40 |  424 |
| `EwNewStringUtf8`      | 0x1dff0 |  400 |
| `EwLoadString`         | 0x1f020 |  928 |
| `EwStringToUtf8`       | 0x22970 |  408 |
| `EwGetVariantOfString` | 0x22b10 |   28 |
| `EwFntOpen`            | 0x23830 |      |
| `EwFntGetMetrics`      | 0x238a0 |      |
| `EwFntGetGlyphMetrics` | 0x238d0 |      |
| `EwFntGetKerning`      | 0x23ae0 |      |
| `EwFntIsGlyphAvailable`| 0x23c60 |      |
| `EwFntLoadGlyph`       | 0x23d50 |      |

The language global is at 0x4d4cc (`.bss`, reached through the GOT at 0x4bac8). The mod patches `libewrte`'s own
`JUMP_SLOT`s: `EwFntGetGlyphMetrics` 0x4bf98, `EwFntGetKerning` 0x4bfa0, `EwFntIsGlyphAvailable` 0x4bfa8,
`EwFntLoadGlyph` 0x4bfb0. *(static; live)*

### Strings

- 3,080 `DuStrings*` / `_DuStrings*` pairs; entry counts and language sets in
  [ew-strings.md](ew-strings.md).
- At least 5,445 distinct `XStringRes` passed to `EwLoadString` directly (7,476 call sites, 357 with a computed
  argument). *(static)*
- The export reads all 3,080 strings. *(live)*
- Sample string data:
  - `DuStringscapsule_imu_joystick_Illegal_floating_point` (`XVariant`) at 0x6203d58: count 11, `SubVariants` NULL.
  - Its `_DuStrings…` array at 0x6203c50, 0x108 bytes: LangIds `3 5 6 7 8 9 10 11 12 13 0`, first entry's block at
    0x1de1d88, offset 0x126.

## DJI Goggles 3 (`zv902`), firmware 01.00.1600

- The export reads 3,137 strings. 3,076 have the same names as on the N3, 61 are only here and 4 are only on the N3.
  *(live)*
- Five strings have different English on the two builds, among them `stitchcalibration_condition_notice_high`, which has
  a `%@` here. On the N3, the code that shows it (`DuStitchCalibrationStitchCaliStartPage_onCaliAccessErrChanged`)
  passes the text to the label as it is, with no substitution. *(static, N3)*
- From a function index of the 01.00.1400 and 01.00.1600 builds (names, addresses, sizes) *(static)*:
  - `libew_gls.so` (111,954,808 B) has every symbol the mod looks up. `DuLanguageLanguageData_OnGetIndex` (64 B),
    `_OnSetIndex` (24 B) and `DuLanguageLanguageSelectorDataSource_DisplayNameForIndex` (152 B) are the N3's sizes;
    `DuLanguageLanguageData_updateLanguage` grew from 156 to 248 B.
  - Identical functions are folded: `DuLanguageLanguageSelectorDataSource_Size` shares its body with
    `DuMenuItemsSafetyFrameLeftRightDataSource_Size` (on the N3 both are `return 11`).
  - Unlike the N3, the library has PLT slots for `DisplayNameForIndex` and `Size`. 01.00.1400 has no caller of either
    (below); the mod takes them over anyway.
  - `libewrte_gfx_soft.11.00.so` is unchanged since 01.00.1400 and a different build from the N3's: the `EwFnt*`
    functions differ in size, and the runtime still calls them through its own PLT.
- Other mods that run on this firmware rely on the same layouts as this mod *(unverified here)*:
  [analog](https://github.com/tinkerglass-org/tinkerglass-mod-analog) patches a picker data source's vtable at +0x58
  (`Size`) and +0x60, and takes over a property setter's GOT slot;
  [aircraft-list](https://github.com/tinkerglass-org/tinkerglass-mod-aircraft-list) wraps a data source's `At` by symbol
  and finds its fields at the N3's offsets; [osd-fonts](https://github.com/tinkerglass-org/tinkerglass-mod-osd-fonts)
  reads the font resource (`dtnf` at `+0`, name at `+0x40`) and writes the glyph destination as `fonts.md` describes.
- A tinkerglass issue reports stored 2 = English and 8 = Portuguese in `/data/us.db` on this firmware, as on the N3.

## DJI Goggles 3 (`zv902`), firmware 01.00.1400

From the public update package `V01.00.1400_zv902_dji_system.bin` (SHA-256 `D52F3ED1…3E9E`); its system module is
signed, not encrypted. *(static)*

| Library                                    |          Size | SHA-256 (start)    |
| ------------------------------------------ | ------------: | ------------------ |
| `/system/lib64/libew_gls.so`               | 109,202,184 B | `47f03ef4cc7ad310` |
| `/system/lib64/libewrte_gfx_soft.11.00.so` |     330,944 B | `b2ea86e651b8e78d` |

`libewrte_gfx_soft.11.00.so` is the one 01.00.1600 ships.

- `libew_gls.so`: `BIND_NOW`; `GNU_RELRO` 0x6886b90–0x6a40000.
  - Every symbol the mod looks up is exported. `DuLanguageLanguageSelectorDataSource_Size` (0x7d83f8) shares its address
    with two other data sources' `Size`: `return 11`.
  - `DisplayNameForIndex` (0x7d8400), `OnSetIndex` (0x7d81e8) and `OnGetIndex` (0x7d82f8, index at `+0x78`) are the N3's
    code. `updateLanguage` maps the index through a jump table instead of T1; the mapping is the same.
  - T1 `12 13 4 3 5 8 9 6 7 10 11`, T3 (0x239ff10) and T2 (0x239ff50) are the N3's values.
  - Slots: `__vmt_DuLanguageLanguageSelectorDataSource` (0x68ccef8) `+0x58` / `+0x60` are `ABS64` to `Size` /
    `DisplayNameForIndex`; `GLOB_DAT` `OnGetIndex` 0x6a16980, `OnSetIndex` 0x6a16988; `JUMP_SLOT` `EwGetVariantOfString`
    0x6a2ea98, `EwSetLanguage` 0x6a33178, `Size` 0x6a332f0, `DisplayNameForIndex` 0x6a332f8. All in RELRO, one
    relocation each.
  - No code calls the `Size` or `DisplayNameForIndex` PLT entries, or takes their address.
- `libewrte_gfx_soft.11.00.so`: `BIND_NOW`; plain `DT_RELA`, ending where `DT_JMPREL` starts. `JUMP_SLOT`s
  `EwFntGetKerning` 0x5fc50, `EwFntIsGlyphAvailable` 0x5fc60, `EwFntGetGlyphMetrics` 0x5fc70, `EwFntLoadGlyph` 0x5fc80,
  in RELRO (0x5ecd0–0x60000).
