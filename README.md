# Locale, a tinkerglass mod

<p align="center">
  <img src="images/screenshot-custom-languages-native-picker.webp" alt="Custom system languages in the native language picker" width="600">
</p>

Your DJI Goggles 3 or N3, in your language. This [tinkerglass](https://github.com/tinkerglass-org/tinkerglass) mod
translates the goggles' own menus into languages DJI never shipped.

## Languages

The languages the mod adds to the goggles:

- 🇺🇦 Українська (Ukrainian)
- 🇵🇱 Polski (Polish)

**Your language 💬 is not here?** You can add it, no coding needed: export the UI texts from your goggles, translate
them, and open a pull request. [How to add a language →](lang/README.md#adding-a-language)

## Use

The languages appear in the native system language picker, **Settings → About → Language**, next to the languages DJI
ships.

Units and a few words DJI never made translatable stay in English.

Translations can be incomplete or wrong: for safety messages, check DJI's English text and documentation.

## Install

### From a release

In the tinkerglass web app, turn on **Developer mode → Show and install untrusted mods**, then add this repository by
its URL, `https://github.com/wingsofovnia/tinkerglass-mod-locale`. The app picks the latest release for your goggles.

Untrusted only means no tinkerglass maintainer has vouched for a release yet. Once one does, the mod shows in the mod
list without the setting.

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

## License

AGPL-3.0-or-later ([LICENSE](LICENSE), [NOTICE](NOTICE)); third-party code and fonts in
[THIRD-PARTY-NOTICES](THIRD-PARTY-NOTICES). Releases are built by CI from a `v<version>` tag; their Corresponding Source
(AGPL §6) is this repository plus tinkerglass at the commit pinned in
[.github/workflows/ci.yml](.github/workflows/ci.yml).

## Disclaimer

An unofficial, non-commercial hobby project, not affiliated with or endorsed by DJI or TARA Systems, and provided
without warranty: use it at your own risk. Trademarks, what the mod does and does not contain, and how to ask for
removal of material: [NOTICE](NOTICE).
