# Locale, a tinkerglass mod

<p align="center">
  <img src="images/screenshot-custom-languages-native-picker.webp" alt="Custom system languages in the native language picker" width="600">
</p>

A [tinkerglass](https://github.com/tinkerglass-org/tinkerglass) mod that adds languages DJI does not ship to the menus
of the DJI Goggles N3 and Goggles 3.

**Status:** alpha, not released yet; tested on the Goggles N3, firmware 01.00.0900, only.

## Languages

The languages the mod adds to the goggles:

- 🇺🇦 Українська (Ukrainian)
- 🇵🇱 Polski (Polish)

**Your language 💬 is not here?** You can add it, no coding needed: export the UI texts from your goggles, translate them,
and open a pull request. [How to add a language →](lang/README.md#adding-a-language)

## Use

The languages appear in the native system language picker, **Settings → About → Language**, next to the languages DJI
ships.

Units and a few words DJI never made translatable stay in English.

Translations can be incomplete or wrong: for safety messages, check DJI's English text and documentation.

## Install

### From a release

Install it from the tinkerglass web app's mod list. Until tinkerglass attests a release, turn on
**Developer mode → Show and install untrusted mods** to see it.

### From source

Mods are built with the [tinkerglass](https://github.com/tinkerglass-org/tinkerglass) CLI in a tinkerglass checkout,
which packs this repo wherever it is. In the tinkerglass checkout, for the Goggles 3:

```sh
tg dev pack --dir=<this repo>   # out/tinkerglass-mod.zip
tg dev build --core-only        # out/tinkerglass-<version>.zip
tg mod apply --allow-untrusted \
  --bundle=out/tinkerglass-<version>.zip \
  out/tinkerglass-mod.zip
```

For the N3, add `--platform=zv300` to `pack` and `build`; the archives then end in `-zv300.zip`. `mod apply` shows the
plan and asks before installing. Follow the mod's log with `tg logs -f --mod=wingsofovnia_locale`.

How the mod works, and how DJI's UI handles languages: [docs/](docs/README.md).

## Future work

- **Goggles 3:** its strings match the N3's ([ew-strings.md](docs/ew-strings.md#across-builds)); confirm the language
  picker works on one.
- **First-boot dialog:** add the languages there too, if it can ever run with tinkerglass
  ([language-system.md](docs/language-system.md#open-questions)).
- **Stale titles after a switch:** rebuild the pages DJI keeps, or restart the UI after a pick
  ([language-system.md](docs/language-system.md#switching-static)).

## License

AGPL-3.0-or-later ([LICENSE](LICENSE), [NOTICE](NOTICE)); third-party code and fonts in
[THIRD-PARTY-NOTICES](THIRD-PARTY-NOTICES). Releases are built by CI from a `v<version>` tag; their Corresponding Source
(AGPL §6) is this repository plus tinkerglass at the commit pinned in [.github/workflows/ci.yml](.github/workflows/ci.yml).

## Disclaimer

An unofficial, non-commercial hobby project, not affiliated with or endorsed by DJI or TARA Systems, and provided
without warranty: use it at your own risk. Trademarks, what the mod does and does not contain, and how to ask for
removal of material: [NOTICE](NOTICE).
