# Embedded Wizard string constants

`libew_gls.so` has two kinds of string constant, each with its own runtime function. Passing one kind to the other's
function crashes the UI.

## Single-language: `XStringRes`

```c
typedef struct {          /* 16 bytes */
    const void *Block;    /* compressed string block, shared by a compilation unit */
    uint64_t    Offset;   /* position inside the block */
} XStringRes;
```

- Read with `EwLoadString(const XStringRes *)`. The code reaches the constant through `adrp` + `add` (a local static).
  *(static)*
- Mostly debug and trace text, but also some visible text ([below](#not-translated)). Hooks on the multi-language path
  do not reach it.

## Multi-language: `XVariant` → `XVariantOfString[]`

The translatable UI strings. Each one is a pair of exported symbols *(static)*:

- `DuStrings<Name>`: the `XVariant`, 24 bytes;
- `_DuStrings<Name>`: its entry array, 24 bytes per language.

```c
typedef struct {               /* 24 bytes */
    const void *Content;       /* XVariantOfString[] */
    uint64_t    NoOfLanguages; /* read as 32-bit */
    const void *SubVariants;   /* style variants; NULL in every string so far */
} XVariant;

typedef struct {               /* 24 bytes */
    uint64_t    LangId;        /* EW language ID; 0 = default; compared as 32-bit */
    const void *Block;         /* \ an XStringRes: &entry->Block */
    uint64_t    Offset;        /* / goes straight to EwLoadString */
} XVariantOfString;
```

- Read with `EwGetVariantOfString(const XVariant *)`. The code reaches the `XVariant` through the GOT (`adrp` + `ldr`,
  an extern). *(static)*
- The layout matches a running UI. *(live)*

### Language sets are not uniform

On the reference build, 2,787 of 3,080 strings have all 11 entries, and 293 have fewer (53 have only the default).
*(static)*

- **Default:** every string has a `LangId` 0 entry, and that is English. No string has an entry for EW 4 (English); a UI
  in English always gets entry 0.
- **Full set:** `{0, 3, 5, 6, 7, 8, 9, 10, 11, 12, 13}`.
- **No string** carries EW 1 or 2.

## Static versus runtime

Pointers are zero in the file and filled at load:

- `XVariant.Content`: `R_AARCH64_ABS64` against `_DuStrings*`;
- each `Block`: `R_AARCH64_RELATIVE`.

Everything else is plain data in the file: counts, `LangId`s, `Offset`s. So the structure and language set of every
string can be read statically. The text is compressed in the blocks; get it from a running UI
([string-extraction.md](string-extraction.md)).

## How the runtime picks a language

`EwGetVariantOfString` calls `EwGetVariantOf` with the entry size, 24, and passes the entry's `XStringRes` (at `+8`) on
to `EwLoadString`. *(static)*

`EwGetVariantOf(variant, 24)` scans the entries for the current language (the global behind `EwGetLanguage`) and for
`LangId` 0, and follows `SubVariants` when set. It returns the match, or the default entry if there is none (NULL if
there is neither, which then crashes; no string lacks a default).

So in an EW language that no string carries, every string shows its default (English) text.

## Answering strings for an added language

`libew_gls.so` calls `EwGetVariantOfString` through its PLT, so the mod takes over that GOT slot
([patching.md](patching.md)) and answers every string fetch of the UI while an added language is on:

```c
static void *hook_get_variant(const void *variant) {
    if (chosen >= 0 && EwGetLanguage() == 1) {
        const char *text = lang_find(&langs[chosen], variant); /* binary search */
        if (text) return EwNewStringUtf8(text, strlen(text));
    }
    return real_get_variant(variant);
}
```

- **Keys:** the language files name each string by its `DuStrings*` symbol ([lang/README.md](../lang/README.md)). At
  start the mod resolves each symbol with `dlsym` (about 3,000, some 30 ms on the N3) and sorts the entries by
  `XVariant` address. Not with `tg_sym_lookup`: for a symbol the build lacks it searches every loaded library, about 50
  ms each. *(live)*
- **Untranslated strings** fall through to the runtime, which shows the default (English) entry, as above.
- **DJI's languages** fail the test and pass straight through.
- **`EwNewStringUtf8`** returns an EW string, the same type as the real function; the runtime owns it.

All of this works on the goggles. *(live)*

## Across builds

The `DuStrings*` names are the same on the N3 (01.00.0900) and the Goggles 3 (01.00.1600): 3,076 strings are on both, 61
only on the Goggles 3 (newer features) and 4 only on the N3. Five strings share a name but have different English, so a
translation of them has to be true on both
([reference-builds.md](reference-builds.md#dji-goggles-3-zv902-firmware-01001600)). *(live)*

## Not translated

Visible single-language (`XStringRes`) text stays as DJI compiled it. Logging every text `libew_gls.so` loaded through
`EwLoadString` while the menus were browsed gave 1,066 texts, nearly all log messages, object names and IDs *(live)*.
The visible ones:

- units in the OSD: `Mbps`, `ms`, `V`, `x`, `°`, `%`, `- m`;
- the language names in the picker (each in its own language, as intended);
- camera format and codec names (`RAW`, `JPEG`, `H.264`, `H.265`…) and `CH1`…`CH8`, `60 MHz`, `50Hz` / `60Hz`;
- a few words: `Screen Recording...`, `Unknown`, `MAX`, `SELinux Error`.

They could only be keyed by address, per build.
