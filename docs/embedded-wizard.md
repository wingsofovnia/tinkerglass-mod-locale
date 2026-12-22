# Embedded Wizard

[Embedded Wizard](https://www.embedded-wizard.de) (EW, by TARA Systems) is a GUI framework for embedded devices. A UI is
written in its own object-oriented language, Chora, in Embedded Wizard Studio, which generates C code. That code runs on
EW's runtime (the RTE) and a graphics engine.

## In the goggles

DJI's stock UI, `dji_glasses`, is an EW application *(static)*:

| Part                                                | File                          |
| --------------------------------------------------- | ----------------------------- |
| the generated UI: classes, strings, fonts, bitmaps  | `libew_gls.so` (about 100 MB) |
| the runtime and software renderer (`Ew*` functions) | `libewrte_gfx_soft.11.00.so`  |
| the host program: starts the UI, settings (`us.db`) | the `dji_glasses` executable  |

The `11.00` in the runtime's name is likely the EW version (**unverified**). Everything this mod changes is in the first
two, through their exported symbols.

## Reading `libew_gls.so`

Generated code keeps Chora's names, so the exported symbols read like the original project *(static)*:

- **`<Unit><Class>_<Method>`:** e.g. `DuLanguageLanguageData_OnSetIndex` is unit `DuLanguage`, class `LanguageData`,
  method `OnSetIndex` (a property setter). `_Init`, `_ReInit` and `_Done` are the constructor, the re-init after a
  language change, and the destructor.
- **Units:** EW's standard ones (`Core`, `Views`, `Effects`, `Resources`, `Graphics`, `Templates`) and DJI's (`Du…` UI,
  `Device…` device interfaces, `Mx…` shared controls, `Uav…`, `Rc…`).
- **Prefixes:** `__vmt_<Class>` the vtable (1,935 classes), `<Unit>g<Name>` an auto object (a singleton, fetched with
  `EwGetAutoObject`), `DuStrings*` / `_DuStrings*` the translatable strings ([ew-strings.md](ew-strings.md)), `DuFont*`
  the fonts ([fonts.md](fonts.md)).
- **Languages** are an EW feature: a constant can carry one value per language, and `EwSetLanguage` switches all of them
  at once ([language-system.md](language-system.md)).
