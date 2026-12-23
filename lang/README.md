# Languages

The translations of DJI's stock UI. Each `<code>.tsv` here is one language the mod adds; it appears in DJI's language
list after DJI's own eleven, in file-name order.

## The files

A language file is plain TSV: one `<key>\t<text>` record per line. Keys starting with `DuStrings` name a UI string, keys
starting with `_` carry metadata (`_name`, the language's own name in the list), and empty lines are ignored.

## Adding a language

The repository holds only translations, none of DJI's own texts. You take the English texts to translate from your own
goggles, with the mod installed:

1. In the tinkerglass console (main menu → tinkerglass), open the mod's page and press **Export for translation**, or
   run `tg dev open wingsofovnia_locale.0`. It writes every UI string in English to the mod's data folder, whatever
   language the goggles are in.

2. Pull the file:

   ```sh
   tg adb && adb pull /data/tinkerglass/data/wingsofovnia_locale/strings.tsv
   ```

3. Start the language file, with the language's own name as the list should show it, and `<code>` its ISO 639-1 code
   (e.g. `uk`):

   ```sh
   { printf '_name\t<name>\n\n'; LC_ALL=C sort -u strings.tsv; } > lang/<code>.tsv
   make lang-fmt-fix
   ```

   The second command removes the strings that stay in English in every language, such as `OK` and model names. The file
   needs the strings of every model, so give `sort` the exports of both the N3 and the Goggles 3. A string it then
   reports twice has different English on the two: keep one line, and make its translation true on both.

4. Translate the second column. Keep the rest of each line as it is:
   - the first column (the key) and the tab;
   - `\n` (line break), `\t` and `\\`;
   - `%@`, which the UI fills in (a number, a name), and `%%`, a literal `%`.

5. Translate every line: one left in English is DJI's text and must not enter the repository. `make lang-fmt` checks the
   keys and the number of strings, but it cannot tell that a line is still in English.

6. Add the language, as its own name and in English, to the list in [README.md](../README.md#languages) and to the
   `Languages:` sentence at the end of `description` in [mod.json](../mod.json). Add its flag and English name to
   `summary` there.

When a firmware adds strings, add them to every language and raise `LANG_KEY_COUNT` in the [Makefile](../Makefile).
Until then the goggles show DJI's English text for them.

## Rules for translating

1. Keep every placeholder the English text has. Each `%@` and `%%` in the English must appear in the translation, and
   the escapes (`\n`, `\t`, `\\`) stay as they are.

2. Do not translate product and feature names: `DJI Fly`, `Air Unit`, `ActiveTrack`, `FocusTrack`, `Easy ACRO`, model
   names, and codec or format names. Name Easy ACRO tricks with the language's own aerobatics words where one exists
   (flip, roll, drift, slide). Keep FPV-only trick names in English: `Power Loop`, `Juicy Flick`. Use the same word in
   every line that names the trick, including tutorials.

3. Use one glossary. Before you translate, pick one term for each recurring concept (aircraft, goggles, remote
   controller, battery, return to home, and so on) and use it everywhere. Do not rename a term later without asking.

4. Write the way a native speaker would. Do not copy the English phrasing word for word, and do not build phrases from
   calques of it.

5. Translate by key, not by text. The same English text under two keys can need two translations, because the screens
   differ. Check where a key is used before you change it, and do not bulk-replace without reviewing the result.

6. Fit the screen. The screen has room for about the length of DJI's text, so compare each translation with the line you
   translated from. A few characters over usually fits. Shorten a label only when its meaning survives. Do not use
   cryptic abbreviations or drop words just to fit. If a line cannot be shortened without losing meaning, leave it long.

## One file for every model

The keys are the strings' names inside DJI's UI, not their addresses. Addresses change with every firmware and goggles
model; the names stay the same (checked on the N3 and the Goggles 3). So one file serves the N3, the Goggles 3 and their
firmware updates alike.

When the models differ, the file holds the strings of all of them. The goggles skip the lines they do not have, and show
English for the strings the file lacks, so a line for one model never breaks another.

## Letters

DJI's fonts hold only the letters DJI's own languages use. While an added language is on, the mod draws Latin and
Cyrillic in Open Sans instead, so every letter of those alphabets works. Other scripts can use only the glyphs DJI's
fonts already have.

How the mod uses these files: [docs/ew-strings.md](../docs/ew-strings.md#answering-strings-for-an-added-language).
