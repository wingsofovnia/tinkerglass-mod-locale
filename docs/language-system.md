# The language system

## Three numbers per language

- **UI index:** the row in the selector, 0–10.
- **EW language ID:** what `EwSetLanguage` / `EwGetLanguage` take and `XVariantOfString.LangId` holds, 0–13.
- **Stored value:** what is saved.

| UI index |   EW | Stored | Language  |
| -------: | ---: | -----: | --------- |
|        0 |   12 |     10 | 简体中文  |
|        1 |   13 |     11 | 繁體中文  |
|        2 |    4 |      2 | English   |
|        3 |    3 |      1 | 日本語    |
|        4 |    5 |      3 | 한국어    |
|        5 |    8 |      6 | Français  |
|        6 |    9 |      7 | Deutsch   |
|        7 |    6 |      4 | Italiano  |
|        8 |    7 |      5 | Español   |
|        9 |   10 |      8 | Português |
|       10 |   11 |      9 | Русский   |

- The numbers are *static*: all three tables below were read.
- The names are **unverified**. They follow DJI's usual order. English = EW 4 / stored 2 is *live*, and stored 8 =
  Portuguese has been reported on a Goggles 3.
- EW 0, 1 and 2 are unused.

Three tables in `libew_gls.so` `.rodata` map between the numbers *(static)*:

| Table                        | Entries                         | Out of range       |
| ---------------------------- | ------------------------------- | ------------------ |
| T1: UI index → EW (11 × u32) | `12 13 4 3 5 8 9 6 7 10 11`     | index > 10 → EW 0  |
| T3: EW → UI index (14 × u32) | `2 0 0 3 2 4 7 8 5 6 9 10 0 1`  | EW > 13 → index 0  |
| T2: EW → stored (14 × u32)   | `2 2 2 1 2 3 4 5 6 7 8 9 10 11` | EW > 13 → stored 2 |

The unused slots read back as English (stored 2), and are highlighted as index 2 (EW 0) or index 0 (EW 1 and 2).

## Storage

`/data/us.db` (SQLite) has a table `user_settings_kv(name TEXT PRIMARY KEY, value INTEGER)` with a row
`name = 'language'`. It holds only the integer. `dji_glasses` keeps the file open. *(live)* Its log strings mention
`/blackbox/gui/us.db`, but that file does not exist.

## Switching *(static)*

1. **`DuLanguageLanguageData_OnSetIndex(obj, N)`:** returns if `obj+0x78 == N`. Otherwise it stores `N` there and
   tail-calls `DuLanguageLanguageData_updateLanguage` through the PLT.

2. **`updateLanguage`:**
   - maps the index through T1 and calls `EwSetLanguage`;
   - maps `EwGetLanguage()` through T2;
   - calls `DeviceUserSettingsLanguage_OnSetValue(EwGetAutoObject(DeviceUserSettingsgLanguage), stored)`.

   `dji_glasses` then writes `us.db` (`gs_set_language_value`); that hop is **unverified**.

   Because the stored value comes from `EwGetLanguage()`, not from the index, anything that changes `EwSetLanguage`'s
   argument also changes what DJI saves. *(live: forcing EW 1 saved English)*

3. **`EwSetLanguage(id)`:** returns if `id` is already current. Otherwise it stores `id` and calls
   `EwReconstructObjects`.

4. **`EwReconstructObjects`:** walks the runtime's global object list and calls `vtable[+0x48]` (`_ReInit`) on each
   object (`node + 8`).

5. **Each `_ReInit`** fetches its strings again. That is EW's generated-code pattern, **unverified** class by class.

Not everything follows: some page titles keep the old language until the UI restarts, e.g. Settings → Safety stays
"Safety" after English → Deutsch. The menu definitions fetch their titles again on every pop-up
(`UavZa5305UavMenuTree_DefineMenu`), so the stale text is in pages already built. DJI's own switch does this too; the
mod's switch inherits it. *(live)*

The language global is in the runtime's `.bss`, so `EwGetLanguage()` returns 0 until a language is set.

## Boot

`gs_init_language` (in the `dji_glasses` executable) reads `us.db`, and `DeviceUserSettingsLanguageValue_Push` hands the
value to EW (both **unverified** beyond their names and log strings). `DuOSDView_onLanguageChanged` then maps the stored
value to an EW language with a jump table and calls `EwSetLanguage`. *(static; live: the `EwSetLanguage(4)` at start)*

## Who reads the language

Only seven functions call `EwGetLanguage`: `DuLanguageLanguageData`'s `OnGetIndex`, `updateIndex` (never called),
`updateLanguage` and `saveLanguageSetting`; `DuOSDView_onLanguageChanged` (a trace after the switch) and
`DuOSDView_onLanguageInit` (only tests for 0); and the first-boot dialog's `onStart`. No layout, format or font depends
on the language number, so EW 1 behaves like any other language. *(static)*

## The index property

`DuLanguageLanguageData`'s selected row is an EW property with getter `DuLanguageLanguageData_OnGetIndex` (stores and
returns `T3[EwGetLanguage()]`) and setter `OnSetIndex` (above). The UI reaches both through `.got` `GLOB_DAT` slots, not
the PLT, and those relocations are in Android's packed format (`DT_ANDROID_RELA`, "APS2"), not plain `DT_RELA`.
*(static; live: patching the two slots moves the highlight and the "Language" row's value)*

## The language selector

`DuLanguageLanguageSelectorDataSource` feeds the list. Its vtable *(static)*:

| Slot                  | Method                                                                                                           |
| --------------------- | ---------------------------------------------------------------------------------------------------------------- |
| +0x40 / +0x48 / +0x50 | `_Init` / `_ReInit` / `_Done`                                                                                    |
| +0x58                 | `DuLanguageLanguageSelectorDataSource_Size`: returns 11                                                          |
| +0x60                 | `DuLanguageLanguageSelectorDataSource_DisplayNameForIndex`                                                       |
| +0x68 … +0x88         | inherited `MxBindableMenuItemSelectorDataSource_` `Min`, `Max`, `Enabled`/`Visible`/`ItemStateAttributeForIndex` |

`DisplayNameForIndex(self, idx)`:

1. If `idx` is not below the virtual `Size()` (`MxBindableMenuItemSelectorDataSource__Size` dispatches through `+0x58`),
   it returns NULL.
2. It gets the `DuLanguagegLanguageData` auto object. If `idx >= 11` it calls `EwPanic`.
3. Otherwise it returns the string at `+0x20 + 8 * idx`.

The eleven names are single-language `XStringRes`. `DuLanguageLanguageData__Init` loads them once (`EwLoadString`, then
`EwShareString`) into `+0x20 … +0x70`, just before the selected index at `+0x78`.

What fixes the count at 11:

- `Size`;
- the panic in `DisplayNameForIndex` and the 11-slot names array;
- T1's 11 entries;
- T2 and T3 saving and highlighting the unused slots as other languages.

The mod works around them ([Added languages](#added-languages)).

The first-boot language dialog (`DuLanguageLanguageSelectionDialog`) has its own data source
(`DuLanguageLanguageSelectionMenuDataSource_Size` / `_At`). *(static)*

## Added languages

How the mod fits its languages into this system.

### One unused EW language for all

EW 0, 1 and 2 are unused: no string carries them, so a UI in one of them shows every string's default (English) entry.
All added languages run in **EW 1**; the string hook decides which text
([ew-strings.md](ew-strings.md#answering-strings-for-an-added-language)). Not 0: `EwGetLanguage()` is 0 before the UI
sets a language, and `updateLanguage` maps an invalid index to 0.

`EwSetLanguage` ignores the current language, so a switch from one added language to another goes through EW 2 to
redraw. *(live)*

### A row per added language

Added language `k` is row `11 + k`. tinkerglass's `analog` mod adds a row to another stock list the same way
(`mods/analog/aircraft_switch.c`).

| Patch     | Where                                                         | Change                                                                                                                                 |
| --------- | ------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------- |
| Row count | `__vmt_DuLanguageLanguageSelectorDataSource` `+0x58` (`Size`) | the original + the number of added languages                                                                                           |
| Row name  | same vtable, `+0x60` (`DisplayNameForIndex`)                  | rows from 11: the language's `_name`, so the original (which panics from 11) never sees them                                           |
| Highlight | `GLOB_DAT` slot of `DuLanguageLanguageData_OnGetIndex`        | while an added language is on, store and return its row instead of `T3[1]` = 0 (Chinese)                                               |
| Selecting | `GLOB_DAT` slot of `DuLanguageLanguageData_OnSetIndex`        | rows from 11: store it, record the choice, call the real `EwSetLanguage(1)`. Other rows: clear the choice, store -1, call the original |

- **Rows from 11 stay away from stock code:** `updateLanguage` would map them to EW 0 and save English.
- **Store -1 before a DJI row:** the original `OnSetIndex` skips an index equal to the stored one, which the getter
  keeps current.
- **Patch `DisplayNameForIndex` before `Size`**, so a failure never shows a row the original would panic on.

Verified on the goggles: the rows, the highlight, switching both ways, and "Мова: Українська" in Settings. *(live)*

### Remembering the choice

DJI cannot save EW 1: `updateLanguage` stores `T2[EwGetLanguage()]`, and T2 stores EW 1 as English. So `us.db` keeps the
last DJI language, and the mod keeps its own record:

- Picking an added language writes its code to `language` in the mod's data folder (`TG_PATH_KIND_DATA`); picking a DJI
  language removes the file.
- At start, while the file names a loaded language, the `EwSetLanguage` hook turns DJI's start-up call into EW 1. DJI's
  own call does the re-apply, on the UI thread.

Verified on the goggles: chosen, power-cycled with tinkerglass starting at boot, came back in it. *(live)*

## Open questions

- The first-boot language dialog still lists only DJI's languages. Likely moot: it appears after setup or a factory
  reset, when tinkerglass is not running yet (a reset wipes `/data/tinkerglass`; **unverified**).
