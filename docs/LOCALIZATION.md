# Languages and profile names

**English** · [Русский](LOCALIZATION.ru.md)

VODKA Players reads the top-level `language` setting from the launcher's configuration. For system or unrecognized values it tries the Windows UI language, then English. The game's own language setting is independent.

The 14 columns are Russian, English, German, French, Spanish, Brazilian Portuguese, Italian, Polish, Turkish, Japanese, Korean, Simplified Chinese, Traditional Chinese and Arabic. The picker also reads `LARP_OVERLAY_THEME` and falls back to Obsidian.

For a new catalog, Russian starts with **Джейсон / Люсия**, English with **Jason / Lucia**, Spanish with **Jason / Lucía** and Japanese with **ジェイソン / ルシア**. Once a user saves a name it stops following the language setting. A translated default that would collide with another active name keeps its previous spelling.

## Correct a translation

1. Edit the appropriate column of [src/i18n.txt](../src/i18n.txt) as UTF-8. Each line contains a key followed by pipe-separated translations. Preserve the separator count, placeholders and meaning of the warning.
2. Run `python3 gen.py` from `src` or use the full build at the repository root. Generated `messages.h` is not tracked.
3. Run the tests after a fresh build. Include the affected language tag and screenshot or reproduction steps in your pull request. Never include a real save or personal data.

## Add a language

Append a column, update the language count in `gen.py`, map the tag in `language.h` and verify the font, text direction and width in both UIs. Extend `test_locales.py`, `test_surface.py` and other checks for the new language count. Test the installer, picker, archive, pause menu and confirmation. Confirm the launcher can actually provide the new language. Never reorder existing indices casually.
