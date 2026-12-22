# Fonts

What the stock UI draws text with, why an added language lacks letters, and how the mod draws them.

## The fonts are subsets

All UI fonts are Embedded Wizard bitmap fonts compiled into `libew_gls.so`: pre-rasterised glyphs at fixed sizes, no
TrueType at run time. Each holds only the characters DJI's own texts use. *(static)*

A missing letter draws as a box (☒). Ukrainian's `Ґ Є І Ї ґ є і ї` are missing from every font; the 2,647-glyph menu
faces also lack the capitals `Й Щ Ь Ю`, which no DJI text uses either. The rest of Ukrainian, and the apostrophe `’`,
are there. *(static; live: `ҐЄІЇ ґєії` drew as `☒☒☒☒ ☒☒☒☒`)* Look-alikes are no way out: Latin `i` `I` `ï` `Ï` exist,
but `є` and `ґ` have none.

Coverage on the reference build *(static)*:

| Font                                                                                       | Glyphs | Cyrillic                                               |
| ------------------------------------------------------------------------------------------ | -----: | ------------------------------------------------------ |
| `DuFontPlainFontSize22` … `40`, `64` (8 sizes)                                             |  2,647 | 59: all 33 lowercase, capitals without `Ё Й Щ Ъ Ы Ь Ю` |
| `DuFontPlainFontSize26FullRange`                                                           | 42,156 | 66                                                     |
| `DuFontPlainFontSize92`                                                                    |     11 | none                                                   |
| `DuFontOSDFontSize26`                                                                      |    285 | 45                                                     |
| `DuFontOSDFontSize22`, `32`, `38`, `ResourcesFont*`, `MxVirtualKeyboardFont`, `XFlatFontM` |    192 | none                                                   |
| `ResourcesDefaultFont`                                                                     |     96 | none                                                   |

## Font data

Each font `<Name>` is a set of symbols: `<Name>` (the font object, 24 B), `___<Name>` (the glyph table, 16 B per glyph),
`____<Name>` (the glyph pixels, compressed) and `_kc_<Name>` (kerning).

Glyph table: a header entry, one entry per glyph sorted by code point, then a zero entry. The code point is the `u16` at
`+0`; the last `u32` is the offset into the pixels; the other fields (origin, size, advance) are **unverified**.
*(static)*

A font handle, as the engine functions get it, is the font resource: 72 B in `.data.rel.ro`, magic `dtnf` at `+0`, the
font's name (`char *`) at `+0x40`, never freed or reused. `EwFntGetMetrics` reads ascent, descent and leading at `+4`,
`+8`, `+0xc`. *(static; live: the names)*

## Drawing other letters

The runtime asks its font engine for each glyph through exported functions, and `libewrte` calls them through its PLT,
so their GOT slots can be taken over: *(static; live)*

| Function                | Answer for our glyph                           |
| ----------------------- | ---------------------------------------------- |
| `EwFntIsGlyphAvailable` | yes                                            |
| `EwFntGetGlyphMetrics`  | its box, origin and advance                    |
| `EwFntLoadGlyph`        | its 8-bit coverage, written to the destination |
| `EwFntGetKerning`       | the TrueType kerning, not DJI's pairs          |

Everything else passes through to the stock engine. tinkerglass's `osd_fonts` mod does the same for the OSD faces on the
Goggles 3 (`mods/osd_fonts/goggles_font.c`).

## What the mod does

- **In an added language (EW 1):** the Latin and Cyrillic letters of the `DuFontPlainFont*` faces come from Open Sans
  Regular (`fonts/`), rasterised with stb_truetype at each face's size, scaled so that its `H` is as tall as DJI's. Open
  Sans is close to DJI's typeface.
- **In DJI's languages:** only letters a `DuFontPlainFont*` face lacks, which would be boxes (the `ї` of "Українська" in
  the language list).
- Other faces and other scripts stay DJI's.

*(live)* Faces seen with the menus: `DuFontPlainFontSize24`, `26FullRange`, `28`, `36` and `38`, with an `H` of 16, 17,
19, 21 and 22 px. Switching between DJI's languages and added ones, both ways, showed nothing wrong.

Rejected: drawing only the missing letters in the added language. Two typefaces in one word look patchy.

## Open questions

- Text that no longer fits with Open Sans's widths and longer translations (only 7 strings tried).
- Which faces all menus use.
