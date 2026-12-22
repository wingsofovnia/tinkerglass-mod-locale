# Locale, a tinkerglass mod

A [tinkerglass](https://github.com/tinkerglass-org/tinkerglass) mod that adds languages DJI does not ship to the menus
of the DJI Goggles N3 and Goggles 3. DJI's own languages are not changed, and nothing on the goggles is written: the mod
works in memory only.

**Status:** alpha, not released yet; tested on the Goggles N3, firmware 01.00.0900, only. Languages: Ukrainian (in
progress).

## Use

The mod has no settings. It adds every language it ships to DJI's own language picker, next to DJI's eleven: pick one in
**Settings → About → Language**, and the menus switch to it. The goggles come back in it after a restart. To go back,
pick one of DJI's languages.

Translations can be incomplete or wrong: for safety messages, check DJI's English text and documentation.

## Install

### From a release

Install it from the tinkerglass web app's mod list. Until tinkerglass attests a release, turn on
**Developer mode → Show and install untrusted mods** to see it.

### From source

Mods are built with the [tinkerglass](https://github.com/tinkerglass-org/tinkerglass) CLI in a tinkerglass checkout,
which packs this repo wherever it is. In the tinkerglass checkout, for the N3 (`zv300`):

```sh
pnpm tg dev pack --dir=<this repo>                       # out/tinkerglass-mod-zv300.zip
pnpm tg dev build --core-only --platform=zv300           # out/tinkerglass-<version>-zv300.zip
pnpm tg mod apply --bundle=out/tinkerglass-<version>-zv300.zip out/tinkerglass-mod-zv300.zip --allow-untrusted
```

For the Goggles 3 the archives have no `-zv300` suffix and `--platform` is left out. `mod apply` shows the plan and asks
before installing. Follow the mod's log with `pnpm tg logs -f --mod=wingsofovnia_locale`.

## Future work

- **Goggles 3:** dump its strings, confirm the names match the N3's, and add it to `platforms`
  ([ew-strings.md](docs/ew-strings.md#open-questions)).
- **Single-language texts:** find which visible texts bypass the translation hook
  ([ew-strings.md](docs/ew-strings.md#open-questions)).
- **Fit:** check for text that no longer fits with longer translations and Open Sans
  ([fonts.md](docs/fonts.md#open-questions)).
- **Language number:** survey code that branches on it ([language-system.md](docs/language-system.md#open-questions)).
- **First-boot dialog:** add the languages there too, if it can ever run with tinkerglass
  ([language-system.md](docs/language-system.md#open-questions)).
- **SELinux enforcing:** confirm the patching works there ([patching.md](docs/patching.md#writing)).
- **Partial patches:** undo the patches already made when a later one fails.
- **Translators without the NDK:** ship a prebuilt dumper with `tools/ew-dump`.

## Repository

| Folder                                    | What                                                  |
| ----------------------------------------- | ----------------------------------------------------- |
| [lang/](lang/README.md)                   | the translations, and how to add a language           |
| [fonts/](fonts/README.md)                 | the font added languages are drawn with               |
| [docs/](docs/README.md)                   | how DJI's UI handles languages, and how the mod works |
| [tools/ew-dump/](tools/ew-dump/README.md) | dumps the UI's strings from the goggles               |

Releases are built by CI from a `v<version>` tag. Their Corresponding Source (AGPL §6) is this repository plus
tinkerglass at the commit pinned in [.github/workflows/ci.yml](.github/workflows/ci.yml).

## License

AGPL-3.0-or-later ([LICENSE](LICENSE), [NOTICE](NOTICE)); third-party code and fonts in
[THIRD-PARTY-NOTICES](THIRD-PARTY-NOTICES).

## Disclaimer

An unofficial, non-commercial hobby project, not affiliated with or endorsed by DJI or TARA Systems, and provided
without warranty: use it at your own risk. Trademarks, what the mod does and does not contain, and how to ask for
removal of material: [NOTICE](NOTICE).
