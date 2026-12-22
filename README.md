# Locale, a tinkerglass mod

A [tinkerglass](https://github.com/tinkerglass-org/tinkerglass) mod that adds languages DJI does not ship to the menus
of the DJI Goggles N3 and Goggles 3. DJI's own languages are not changed, and no DJI or system file is: the mod works in
the running UI's memory.

**Status:** alpha, not released yet; tested on the Goggles N3, firmware 01.00.0900, only.

## Languages

The languages the mod adds to the goggles:

- Українська (Ukrainian) ![i18n: Refined](https://img.shields.io/badge/i18n-Refined-yellow)
- Polski (Polish) ![i18n: Draft](https://img.shields.io/badge/i18n-Draft-lightgrey)

To add one, see [lang/README.md](lang/README.md#adding-a-language).

## Use

The mod has no settings. It adds every language it ships to DJI's own language picker, next to DJI's eleven: pick one in
**Settings → About → Language**, and the menus switch to it. The goggles come back in it after a restart. To go back,
pick one of DJI's languages. A few page titles keep the previous language until the goggles restart: DJI's menus do the
same when switching between DJI's own languages. Units and a few words outside DJI's translatable texts
(`Screen Recording...`, `Unknown`) stay in English ([ew-strings.md](docs/ew-strings.md#open-questions)).

Translations can be incomplete or wrong: for safety messages, check DJI's English text and documentation.

## Install

### From a release

Install it from the tinkerglass web app's mod list. Until tinkerglass attests a release, turn on
**Developer mode → Show and install untrusted mods** to see it.

### From source

Mods are built with the [tinkerglass](https://github.com/tinkerglass-org/tinkerglass) CLI in a tinkerglass checkout,
which packs this repo wherever it is. In the tinkerglass checkout, for the N3 (`zv300`):

```sh
tg dev pack --dir=<this repo>                       # out/tinkerglass-mod-zv300.zip
tg dev build --core-only --platform=zv300           # out/tinkerglass-<version>-zv300.zip
tg mod apply --bundle=out/tinkerglass-<version>-zv300.zip out/tinkerglass-mod-zv300.zip --allow-untrusted
```

For the Goggles 3 the archives have no `-zv300` suffix and `--platform` is left out. `mod apply` shows the plan and asks
before installing. Follow the mod's log with `tg logs -f --mod=wingsofovnia_locale`.

## Repository

| Folder                                    | What                                                  |
| ----------------------------------------- | ----------------------------------------------------- |
| [lang/](lang/README.md)                   | the translations, and how to add a language           |
| [fonts/](fonts/README.md)                 | the font added languages are drawn with               |
| [docs/](docs/README.md)                   | how DJI's UI handles languages, and how the mod works |

Releases are built by CI from a `v<version>` tag. Their Corresponding Source (AGPL §6) is this repository plus
tinkerglass at the commit pinned in [.github/workflows/ci.yml](.github/workflows/ci.yml).

## Future work

- **Goggles 3:** dump its strings, confirm the names match the N3's, and add it to `platforms`
  ([ew-strings.md](docs/ew-strings.md#open-questions)).
- **First-boot dialog:** add the languages there too, if it can ever run with tinkerglass
  ([language-system.md](docs/language-system.md#open-questions)).
- **Stale titles after a switch:** rebuild the pages DJI keeps, or restart the UI after a pick
  ([language-system.md](docs/language-system.md#switching-static)).

## License

AGPL-3.0-or-later ([LICENSE](LICENSE), [NOTICE](NOTICE)); third-party code and fonts in
[THIRD-PARTY-NOTICES](THIRD-PARTY-NOTICES).

## Disclaimer

An unofficial, non-commercial hobby project, not affiliated with or endorsed by DJI or TARA Systems, and provided
without warranty: use it at your own risk. Trademarks, what the mod does and does not contain, and how to ask for
removal of material: [NOTICE](NOTICE).
