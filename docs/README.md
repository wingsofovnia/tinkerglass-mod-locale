# Docs

How the DJI goggles' stock UI handles languages and text, and how this mod adds languages to it.

## What the mod does

It adds languages DJI does not ship to the goggles' own menus. Each added language appears in DJI's language picker in
Settings next to DJI's eleven; picking it switches the menus to it, and the goggles come back in it after a restart.
Strings without a translation stay in English. DJI's own languages are not changed.

## Overview

The stock UI is an [Embedded Wizard](embedded-wizard.md) application. The mod changes it only in memory, in the running
UI, by swapping pointers at start ([patching.md](patching.md)); no DJI or system file is modified. It works on the
reference build *(live)*. On the Goggles 3 the strings were read live and the 01.00.1400 binaries checked; the picker is
not tried there yet ([reference-builds.md](reference-builds.md#dji-goggles-3-zv902-firmware-01001600)).

1. **Text.** DJI's UI keeps one entry per language in each translatable string, and three EW language numbers are
   unused. The mod switches the UI to unused EW 1 and answers every string from a language file; strings the file lacks
   show their English default. [ew-strings.md](ew-strings.md), [lang/README.md](../lang/README.md)
2. **Letters.** DJI's fonts hold only the letters DJI's own texts use, so Ukrainian's `ї`, `є` and others would be
   boxes. In an added language the mod draws Latin and Cyrillic in Open Sans. [fonts.md](fonts.md)
3. **Language picker.** DJI's language picker lists a fixed eleven languages. The mod adds each language file to it, and
   makes picking one switch to EW 1. [language-system.md](language-system.md#added-languages)
4. **Persistence.** DJI saves EW 1 as English, so the mod keeps the choice in its own file and turns DJI's start-up
   language into the added one. [language-system.md](language-system.md#remembering-the-choice)

## Alternatives considered

### Patching or replacing `libew_gls.so`

All text is compiled into `libew_gls.so`. New text needs bigger string arrays, which means rebuilding DJI's Embedded
Wizard project, and that is not available.

### Pointing string entries at our own data

The mod could write new string entries into the running library instead of hooking the lookup. That needs Embedded
Wizard's undocumented string compression, for every build.

### Replacing a shipped language

The same text hook on a shipped language's EW number needs no picker or persistence changes. It is simpler, but it takes
a language away from everyone who uses it.

## Documents

| Document                                     | Subject                                                                                     |
| -------------------------------------------- | ------------------------------------------------------------------------------------------- |
| [embedded-wizard.md](embedded-wizard.md)     | What Embedded Wizard is, how DJI's UI is built with it, reading its symbols                 |
| [ew-strings.md](ew-strings.md)               | EW string constants, how the runtime picks a language, how the mod answers strings          |
| [language-system.md](language-system.md)     | DJI's language numbers, storage, switching, the picker; the mod's picker entries and choice |
| [fonts.md](fonts.md)                         | The UI's bitmap fonts, the missing letters, and how the mod draws them                      |
| [patching.md](patching.md)                   | What the mod patches, how slots are found and written, timing in tinkerglass                |
| [string-extraction.md](string-extraction.md) | The mod's "Export texts for translation" entry: how it reads every UI string in English     |
| [pitfalls.md](pitfalls.md)                   | Traps                                                                                       |
| [reference-builds.md](reference-builds.md)   | Per-build hashes, addresses, sizes, counts                                                  |

Facts carry a tag: *static* (read from the binaries), *live* (seen in a running UI) or *unverified*. They were found on
the reference build, Goggles N3 (`zv300`) firmware 01.00.0900, unless a section says otherwise.
