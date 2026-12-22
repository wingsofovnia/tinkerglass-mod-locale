# Languages

The translations of DJI's stock UI. Each `<code>.tsv` here is one language the mod adds; it appears in DJI's language
list after DJI's own eleven, in file-name order.

## The files

A language file is plain TSV: one `<key>\t<text>` record per line. Keys starting with `DuStrings` name a UI string, keys
starting with `_` carry metadata (`_name`, the language's own name in the list), and empty lines are ignored.

## Adding a language

The repository holds only translations, none of DJI's own texts. You take the texts to translate from your own goggles:

1. Set the goggles to the language you translate from: English, or whichever of the languages you know best. A string
   DJI lacks in that language comes out in English.

2. Dump the texts with [tools/ew-dump](../tools/ew-dump/README.md).

3. Start the file, with the language's own name as the list should show it, and `<code>` its ISO 639-1 code (e.g. `uk`):

   ```sh
   cd "$(git rev-parse --show-toplevel)" &&
     { printf '_name\t<name>\n\n'; cat tools/ew-dump/out/strings.tsv; } > lang/<code>.tsv
   ```

4. Translate the second column. Keep the rest of each line as it is:
   - the first column (the key) and the tab;
   - `\n` (line break), `\t` and `\\`;
   - `%@`, which the UI fills in (a number, a name), and `%%`, a literal `%`.

5. Delete the lines you did not translate before you commit, so that no DJI text enters the repository.

A translation does not have to be complete: any string the file lacks shows DJI's English text, so a language can grow
screen by screen.

## One file for every model

The keys are the strings' names inside DJI's UI, not their addresses. Addresses change with every firmware and goggles
model; the names are expected not to. So one file serves the N3, the Goggles 3 and their firmware updates alike.

When the models differ, the file holds the strings of all of them. The goggles skip the lines they do not have, and show
English for the strings the file lacks, so a line for one model never breaks another.

## Letters

DJI's fonts hold only the letters DJI's own languages use. While an added language is on, the mod draws Latin and
Cyrillic in Open Sans instead, so every letter of those alphabets works. Other scripts can use only the glyphs DJI's
fonts already have.

How the mod uses these files: [docs/ew-strings.md](../docs/ew-strings.md#answering-strings-for-an-added-language).
