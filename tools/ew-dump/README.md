# ew-dump

Dumps every multi-language string of the goggles' stock UI, keyed by its symbol.

```sh
./dump.sh            # writes ./out
./dump.sh <dir>      # writes <dir>
```

It builds the dumper, restarts the stock UI once with it on the connected goggles (the screen goes dark for a few
seconds), pulls the result, and puts everything back, including a running tinkerglass session. Nothing on the goggles is
changed.

The text comes out in the goggles' current language: set them to the language you translate from first.

## Needs

- `tg` (`npm i -g tinkerglass`).
- `adb` ([Android platform-tools](https://developer.android.com/tools/releases/platform-tools)).
- Android NDK r25 or newer, in `ANDROID_NDK_HOME`, `ANDROID_NDK_ROOT`, `~/Library/Android/sdk/ndk/*` or
  `~/Android/Sdk/ndk/*`.

## Output

| File          | Content                                                       |
| ------------- | ------------------------------------------------------------- |
| `strings.tsv` | `<symbol>\t<text>`, the format of `lang/*.tsv`                |
| `device.txt`  | model, firmware, EW language, string counts (ok, fail, crash) |

To start a translation from a dump, see [lang/README.md](../../lang/README.md#adding-a-language).

## If it goes wrong

- **The script hangs and `adb shell` does not answer:** power-cycle the goggles and run it again.
- **"the stock UI did not stop":** restart the goggles and run it again.

How it works: [docs/string-extraction.md](../../docs/string-extraction.md).
