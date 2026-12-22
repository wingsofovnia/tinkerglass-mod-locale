# Extracting the UI text

The text is compressed in `libew_gls.so`, and only the EW runtime of a running UI can decode it. So the mod, which runs
inside the UI, dumps it: the **Export texts for translation** entry on its page writes every translatable string in
English to `strings.tsv` in the mod's data folder (`dump.c`).

## Method

1. The entry runs `dump_button.c`, a separate program that cannot touch the UI: it creates `dump-request` in the mod's
   data folder. tinkerglass reports the change to the mod (`tg_mod_changed(TG_CHANGED_DATA)`), which removes the file
   and posts the dump to the UI thread (`ui_post`), as EW requires.
2. Find `libew_gls.so` with `dl_iterate_phdr`, and read its dynamic symbol table (`DT_SYMTAB`, `DT_STRTAB`, the count
   from `DT_HASH` or `DT_GNU_HASH`). Take every `STT_OBJECT` named `DuStrings*` of size 24. No address list is needed,
   so it works on any build.
3. For each `XVariant`, take the entry with `LangId` 0, the English default ([ew-strings.md](ew-strings.md)), and read
   it with `EwLoadString` on its `XStringRes`, then `EwStringToUtf8`. The UI's language does not change.
4. Write `<symbol>\t<text>`, sorted by symbol, with `\n`, `\t` and `\\` escaped (the language-file format), to a
   temporary file, and rename it to `strings.tsv`.

## Results on the reference build

- **Multi-language:** 3,080 strings, all read, with the UI in an added language; the same file a dump from a UI in
  English gave. *(live)*
- **Single-language:** not dumped. The code passes at least 5,445 distinct `XStringRes` to `EwLoadString` (7,476 call
  sites, 357 with a computed argument). *(static)*
