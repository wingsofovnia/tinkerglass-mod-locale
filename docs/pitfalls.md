# Pitfalls

- **`EwLoadString` on an `XVariant` crashes** (`SIGSEGV`, no error return). It reads field 0 as a block pointer, but in
  an `XVariant` that field points at the entry array. UI strings go to `EwGetVariantOfString`.
- **Read the relocations, not only the bytes.** Pointers in the string data are zero in the file.
- **Android packs most relocations.** `libew_gls.so` keeps its `GLOB_DAT` and relative relocations in `DT_ANDROID_RELA`
  ("APS2", SLEB128 groups); only the PLT's are plain `DT_JMPREL`. A GOT patcher that reads only `DT_RELA` finds nothing.
  *(static; live)*
- **Addresses are base-relative, not file offsets.** In `libew_gls.so` the writable segments are 0x2000 higher in memory
  than in the file. ASLR moves the base on every load.
- **RELRO is read-only after load** (`BIND_NOW`). `mprotect` the page, write, and protect it again.
- **SELinux decides where code may load from.** `/data` is mounted `rw,nosuid`, not `noexec`, but under enforcing the
  UI's domain (`dji_services`) may not map code from it (tinkerglass's checker rule `n3.data-exec`). A UI started from
  the ADB shell runs in `su` and may.
- **Under enforcing the ADB shell cannot see other domains' processes:** `pidof` and `ps` return nothing for
  `dji_glasses` or `tgd`, and `getenforce` and `/proc/version` are denied. Ask tinkerglass (`tg status --json`) and init
  (`getprop init.svc.dji_glasses`) instead. *(live)*
- **Preloads run in more than one process.** Programs started by `dji_glasses` inherit `LD_PRELOAD`. tinkerglass calls
  `tg_mod_init` only in the UI process; code outside it must cope.
- **`EwGetLanguage()` is 0 until the UI sets a language.** Never cache it at init, and never use EW 0 as a real
  language.
- **`EwSetLanguage` ignores the current language:** setting it again redraws nothing.
- **Unused language slots read back as English** in DJI's storage and highlight.
- **Many strings lack some languages:** 293 of 3,080; such a language shows English.
- **EW state changes belong on the UI thread** (`EwSetLanguage`, `EwReconstructObjects`).
- **tinkerglass installs assets without their folders:** `lang/uk.tsv` becomes `assets/uk.tsv`, so two assets with the
  same file name collide.
- **Build for Android API 28.** With API 29 or later, clang emits `R_AARCH64_TLSDESC` relocations that the goggles'
  Android 9 bionic cannot resolve: a `SIGSEGV` on the first `__thread` access.
  *(unverified here; tinkerglass builds for API 28)*
