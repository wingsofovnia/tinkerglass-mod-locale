# Extracting the UI text

The text is compressed in `libew_gls.so`, so `tools/ew-dump` takes it from a running UI with the runtime's own decoder.

## Method

1. Retry `dlsym(RTLD_DEFAULT, …)` for `EwGetLanguage`, `EwGetVariantOfString` and `EwStringToUtf8` until
   `EwGetLanguage() > 0`.
2. Find `libew_gls.so` with `dl_iterate_phdr`, and read its dynamic symbol table (`DT_SYMTAB`, `DT_STRTAB`, the count
   from `DT_HASH` or `DT_GNU_HASH`).
3. Take every `STT_OBJECT` named `DuStrings*` (not `_DuStrings*`) of size 24. No address list is needed, so it works on
   any build.
4. Call `EwGetVariantOfString`, then `EwStringToUtf8`, on each. A `SIGSEGV` / `SIGBUS` handler with `sigsetjmp` skips a
   string that crashes.

It runs on a background thread while the UI runs. That worked without a crash, but EW is not known to be thread-safe.

## Output

| File          | Content                                                                                                             |
| ------------- | ------------------------------------------------------------------------------------------------------------------- |
| `strings.tsv` | `<symbol>\t<text>`, sorted by symbol, `\n` `\t` `\\` escaped: the language-file format. Failed strings are left out |
| `device.txt`  | model, firmware, kernel, EW language, `libew_gls.so` base, counts (ok, fail, crash). Written last                   |

The text comes out in the UI's current language; a string that language lacks comes out in English.

## Running it

`tools/ew-dump/dump.sh`:

1. stops a running tinkerglass session, found with `tg status --json`;
2. stops init's stock UI (`setprop dji.glasses_service 0`, then waits for `init.svc.dji_glasses` to read `stopped`);
3. starts `dji_glasses -g -f` from the ADB shell with the dumper (in `/data/local/tmp`) in `LD_PRELOAD`, and pulls
   `/data/dji/ew_dump/`;
4. kills that UI, removes the files, and starts the stock UI and the session again, also on failure.

A UI started from the root ADB shell runs in the shell's `su` domain, so it may load code from `/data/local/tmp` under
SELinux enforcing. *(live)*

## Results on the reference build

- **Multi-language:** 3,080 strings, 3,080 decoded. *(live)*
- **Single-language:** not dumped. The code passes at least 5,445 distinct `XStringRes` to `EwLoadString` (7,476 call
  sites, 357 with a computed argument). *(static)*
