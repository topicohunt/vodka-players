# VODKA Players

**1.1-rc.1 test build for Vodka Continued 1.1.5 (Legacy only).** The Windows installer built from this branch is experimental. The public 1.0 download below still targets original VODKA. Read the [Continued test guide](docs/CONTINUED.md) before installing.

**English** · [Русский](README.ru.md)

**[Download for Windows x64](https://github.com/topicohunt/vodka-players/releases/latest) · [Report a problem](https://github.com/topicohunt/vodka-players/issues/new/choose) · [Contribute](CONTRIBUTING.md)**

**VODKA Players** by **topico** lets several people play GTA VI on one Windows PC with separate local story saves, game settings and key bindings. Choose a player before launch or switch profiles from the pause menu. The manager works with VODKA by skuza and [VISE](https://github.com/letilav0/VISE).

**Your existing progress stays with the first profile.** A second profile starts with its own save directory. Renaming a player never moves a save.

**Tested in game on Windows.** The maintainer confirmed separate story saves and switching profiles via **Esc → Switch profile** in VODKA Players 1.0 with VODKA 0.7.5 and game build `1.0.2.1`. Switching restarts the game. Save first.

![VODKA Players 1.0 in the Obsidian theme with Jason and Lucia, rename pencils and an Add player button](docs/images/picker-en.png)

*Interface preview rendered from the source with sample data. The game and VODKA are supplied separately.*

## Community & support

- [Ask a question or report a bug](https://github.com/topicohunt/vodka-players/issues/new/choose). English and Russian are both welcome.
- [Open a pull request](https://github.com/topicohunt/vodka-players/pulls) for a fix or translation. See the [build guide](docs/BUILD.md) and [architecture](docs/ARCHITECTURE.md).
- [Release notes](CHANGELOG.md) · [Troubleshooting](docs/TROUBLESHOOTING.md) · [Security](SECURITY.md)

## Requirements

- Windows 10 or 11 x64, a working VODKA installation and your own game files. Launch the game normally at least once before installing.
- Version 1.0 targets the VODKA 0.7.5 launcher and the [VISE 0.6.0](https://github.com/letilav0/VISE/releases/tag/v0.6.0) compatibility profile for game build `1.0.2.1`. Other combinations are unverified.
- Write access to the selected installation and data directories. The Windows installer is unsigned.

The 1.0 installer looks for `vodka.exe`. It does not target Vodka Continued or Tequila. **Back up your data directory and any external bindings file before first use.**

## Quick start

1. Close the game and VODKA. Download **VodkaPlayers-1.0-win64.zip** under [Releases](https://github.com/topicohunt/vodka-players/releases/latest). Extract it before running the installer.
2. Run `VodkaPlayers-Setup-1.0.exe`. Check the detected folder containing `vodka.exe`. Use **Browse** if you have several installations. Review the launcher configuration path before confirming.
3. Accept the offer to open **VODKA** or open it later. Choose **Play** in VODKA, select a profile and press **Enter** or **A**. The last player is highlighted at the next launch.

The offline installer includes the VISE loader, core, compatibility profiles and the Players plugin. If you already use a different `xinput1_4.dll` loader, read [Installation and removal](docs/INSTALL.md) first. Running the manager directly opens a preview. Changes made in that preview are temporary.

### Two people sharing a PC

Use **Jason** for the existing playthrough and **Lucia** for a new one. Use the pencil to rename either profile or choose **Add player**. Names that you set stay unchanged when you switch the launcher language. **Settings → Players** lets you archive a profile. Restore it from **Settings → Archive**. Up to 24 active profiles are supported.

### Switch profile in the pause menu

**Save at home before switching.** Choose **Esc → Switch profile**, select another player and confirm. **No** is selected first. **Yes** requests a normal game exit, waits for it to finish and relaunches the selected profile. The mod cannot save for you. Unsaved progress will be lost.

![The current player is pinned above the list of other profiles](docs/images/switch-en.png)

Use arrow keys, the D-pad or the left stick to move. **Enter / A** confirms. **Esc / B** goes back. Mouse selection works with a visible cursor. [See the restart warning](docs/images/confirm-en.png).

### What is separate?

- Each profile has its own story save, storage and local settings directory. The first launch of an additional profile can copy existing settings and keyboard bindings once. It never copies story progress.
- Launcher-wide overrides remain shared. Profiles do not provide access control or guaranteed parental restrictions. See [Data layout and recovery](docs/DATA.md).
- The picker follows the VODKA theme and language. The pause page uses an opaque graphite background. The project includes 14 interface languages. See [Translation guidelines](docs/LOCALIZATION.md).

## Build from source

On Linux with Python 3.12, GCC, Cairo, curl and Git, start in the repository root.

```bash
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements.txt
bash scripts/build.sh
bash scripts/test.sh
```

The build checks the pinned VISE bundle digest. [Build, test and package a release](docs/BUILD.md) explains offline inputs, verification and the optional Windows test plan.

## License and credits

The original VODKA Players code and documentation are available under [GPL-3.0-or-later](LICENSE). Third-party files retain their own [notices](THIRD_PARTY.md). Forks, improvements and translations are welcome.

- **topico** ([@topicohunt](https://github.com/topicohunt)) maintains VODKA Players.
- **skuza** and contributors develop [VODKA](https://github.com/skuza-oss/vodka).
- **letilav0** and contributors maintain [VISE](https://github.com/letilav0/VISE).

This is an independent community add-on. The project does not distribute VODKA itself, game code, game assets, saves, proprietary SDKs or account credentials. It is unaffiliated with Rockstar Games, Take-Two Interactive, Microsoft and the upstream projects.
