@README.md

## Keeping these notes current

- When you add, rename, split or remove a document in `docs/`, update the table in `README.md` in the same change: one
  row per document, a one-line subject.
- Put a new finding in the document whose subject it belongs to. Start a new document only for a new subject, with a
  descriptive, reusable filename (not named after a session, model or date).
- Name things by exported symbol in the general documents. Addresses (relative to the library's load base, as `llvm-nm`
  prints them, not file offsets), hashes and counts go in `reference-builds.md`, under a heading per model and firmware.
- Tag every fact *static*, *live* or *unverified* (see the end of `README.md`). When you verify or disprove an
  unverified fact, change its tag or correct it, and keep a short note of what was believed before when that matters.
- Keep the documents standalone: no paths or references outside this repository except public URLs and the tinkerglass
  repository.
- Never put SELinux workarounds or research-only tools in these documents as something the mod relies on.
