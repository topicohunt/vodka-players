# Profiles, saves and recovery

**English** · [Русский](DATA.ru.md)

[Home](../README.md) · [Installation](INSTALL.md)

VODKA passes the data root as `LARP_DATA_DIR`. A numeric profile ID, independent of the display name and its position on screen, determines the directory. For example, with `D:\Games\Data` as the original root, profile 1 keeps that path and profile 2 uses `D:\Games\Data\VodkaPlayer2`. Renaming profile 2 never changes its path.

## Files to back up

- Within each root, `7952987A\saves`, `7952987A\storage` and `7952987A\settings.ini` belong to that playthrough.
- Profile 1 uses the original keyboard bindings when supplied via `LARP_MNK_BINDINGS`. Additional profiles use `bindings.ini` in their own root. Existing settings and bindings are never overwritten by the seeding step. Missing files may be seeded from the first profile. No story saves are seeded.
- `VodkaPlayers.dat` in the original root holds the profile catalog. `VodkaPlayers.dat.bak` holds its previous state after an edit. Neither is a story save. Keep both along with **all** profile directories.
- `HKCU\Software\VodkaPlayers` stores the last installation folder and a recent profile ID per data root. A missing hint selects the first available player.

Do not point VODKA's base data folder at a numbered child. Do not mix this setup with a separate `LARP_SAVE_PROFILE` override. The manager rejects conflicting paths to avoid silently using a different playthrough.

## Archive and restore

Open **Settings → Players** to remove a player from the active list. This archives the entry without deleting saves. The last active player cannot be archived. To bring one back, open **Settings → Archive**. Resolve any name collision first. Profile IDs are never reassigned by renaming or restoring.

## Recover a damaged catalog

Close the game and launcher. Make a separate copy of the complete data directory before changing anything. If the current catalog is corrupt, keep it under a different filename and **copy** a known good `VodkaPlayers.dat.bak` to `VodkaPlayers.dat`. Open the picker and check all names and folders before starting a game. A previous catalog can be missing recent entries. If the IDs are unclear, stop and restore a matching complete backup instead of creating replacement profiles over existing folders.

Profile separation is for convenience on a shared computer. Anyone who can access the directories can read the files. There is no password, parental lock or cloud synchronization service.
