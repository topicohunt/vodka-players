# Installing VODKA Players on Windows

**English** · [Русский](GUIDE.ru.md)

[Home](../README.md) · [Data and recovery](DATA.md)

## Before you start

1. Start VODKA normally once. Check that the unmodified installation can load a game. Note the core path and data directory in VODKA's folder settings.
2. Close the game and launcher. Back up the entire data directory, your launcher configuration and any external keyboard bindings. If you already use VISE, copy your existing loader, core, profiles, plugins and configuration as well.
3. Download the Windows ZIP and `SHA256SUMS.txt` from the same [release](https://github.com/topicohunt/vodka-players/releases). In PowerShell, compare the output below with the ZIP entry. A mismatch means you should stop and download a fresh copy.

```powershell
Get-FileHash -Algorithm SHA256 .\VodkaPlayers-1.0-win64.zip
```

The checksum detects corruption. The installer has no publisher signature. Only run copies you trust.

## Installer behavior

Run `VodkaPlayers-Setup-1.0.exe` from the extracted archive. It checks for open processes before folder selection and again before installation. It looks for a valid core in the configured path, the current user's VODKA registry entries, the remembered folder, local app data and the installer directory. Check the detected folder, especially for portable installations. You can also select the adjacent `mods` folder.

The installer puts `VodkaPlayers.exe` beside `vodka.exe`. It installs `plugins/VodkaPlayers.asi` and the required VISE components. It keeps an existing `vise.ini`. If a different loader uses `xinput1_4.dll`, installation may replace it and disrupt other mods. Previous copies of replaced files go into a timestamped `VP-backup-…` folder beside the core. Keep that folder. It holds installation files, separate from your save backup.

When the launcher configuration is recognized, setup updates `paths.larpExe` and leaves other settings in place. Otherwise select `VodkaPlayers.exe` manually under VODKA's core path setting. The final prompt opens VODKA only if you choose **Yes**.

## Start a session

1. Open VODKA and click **Play**. Pick a player. A remembered selection is a suggestion, never an automatic launch.
2. To rename a profile, use its pencil and save. To create one, click **Add player**. A maximum of 24 active players and 128 total catalog IDs apply.
3. At the title prompt, the manager tries to continue once when it recognizes the account screen. Continue manually if needed. The game's own account label can still read PLAYER.
4. Save normally in the game. To hand over the PC, choose **Esc → Switch profile**, review the selected player and confirm. If the game asks to exit, respond to its prompt. Keep VODKA open during the restart.

## Disable or remove

Set the VODKA core path back to the original `vodka.exe` and close both programs. Move `VodkaPlayers.exe` and `plugins/VodkaPlayers.asi` outside the installation. Restore any replaced third-party loader files from the correct backup if needed. Preserve VISE files shared with other mods. Leave the data directory intact. The original core will use the first profile's data again.

[If the picker or the pause item is missing](TROUBLESHOOTING.md)
