# Releases

**English** · [Русский](docs/CHANGELOG.ru.md)

## 1.0 — First public release

VODKA Players brings separate local GTA VI playthroughs to a shared Windows PC running VODKA.

- Choose a profile before launch. The last player is highlighted next time.
- Rename, add, archive and restore profiles. Custom names survive language changes.
- Switch from the pause menu with a restart warning. Keyboard, mouse and XInput controls are supported.
- Keep separate story saves and local settings. New profiles can inherit existing keyboard bindings once.
- Use the VODKA launcher theme and one of 14 interface languages.
- Install offline with the bundled VISE 0.6.0 components.

**Before installation**, back up the data directory and external bindings. Existing progress stays with the first player. Save in-game before switching. The installer is unsigned.

**Tested in game on Windows.** The maintainer confirmed separate story saves and switching profiles via **Esc → Switch profile** in VODKA Players 1.0 with VODKA 0.7.5 and game build `1.0.2.1`. Switching restarts the game. Save first.

The Linux test suite uses simulated Windows and VISE APIs. Title-screen recognition and pause controls can vary by build, resolution and input mapping.

[Installation](docs/INSTALL.md) · [Source and build](docs/BUILD.md)
