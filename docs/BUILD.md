# Build and test VODKA Players 1.1-rc.1

**English** · [Русский](BUILD.ru.md)

The supported build path uses Linux x86-64 to cross-compile Windows x64 binaries. You do not need a copy of the game to run the automated suite.

## Toolchain

Use GCC with UBSan, Python 3.12 with venv and pip, Cairo, curl, Git and Zig 0.14.1. On Ubuntu, install `build-essential python3-venv libcairo2 curl git`. Run these commands from a fresh checkout.

```bash
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements.txt
bash scripts/build.sh
bash scripts/test.sh
```

The build uses `ZIG` if set, then `zig` on PATH, then the compiler installed by the `ziglang` wheel. A conflicting system installation can be overridden with an absolute `ZIG` path.

## Third-party input

The build downloads the Windows x64 runner bundle from [VISE 0.6.0](https://github.com/letilav0/VISE/releases/tag/v0.6.0). For an offline build with tools already installed, set `VISE_ZIP` to your local copy of `VISE-Runner-Bundle-0.6.0-windows-x64.zip`. The file is checked before packaging.

```text
SHA-256  b4ca6e45c62f8eab523cbfc78bdc386831e7e908ee271f745964c14f002515ae
```

`src/gen.py` produces the localization tables. `src/build.sh` builds the manager and plugin. `src/bundle.py` verifies its input and creates the payload, file list and resource manifest. `src/setup.sh` embeds the payload into the installer. The three resulting binaries in the root are `VodkaPlayers.exe`, `VodkaPlayers.asi` and `VodkaPlayers-Setup-1.1-rc.1.exe`.

## Automated checks

- `test_model.py` and `test_catalog.py` cover profile selection, name persistence, external changes, archive recovery and restart handling.
- `test_locate.py`, `test_setup.py` and `test_package.py` check setup behavior, JSON edits, actual PE resources, architecture, exports and file versions.
- `test_locales.py` exercises every language. `test_menu.py`, `test_surface.py` and `test_glyph.py` exercise layout, opaque compositing and text metrics.
- `test_native.py`, `test_pair.py`, `test_icon_flow.py`, `test_icon.py`, `test_start.py` and `test_screen.py` cover simulated VISE events, input and detection.

Set `PAUSE_CROP` to an absolute path to your own 1440-pixel-high neutral pause menu crop for additional compositor checks. `ACCOUNT_CROP` accepts a private account prompt reference. Both are optional. Keep these files outside the project. To regenerate documentation previews with sample data, run `python3 src/preview.py`. Appearance depends on installed fonts.

## Manual Windows checklist

1. Back up a disposable test catalog. Confirm that setup blocks a running game before folder selection, accepts a different folder and offers to start VODKA.
2. Start a first profile from Play, save normally and start a second one. Confirm distinct progress. Change bindings independently, then check both profiles again.
3. Rename one profile, switch the launcher language and relaunch. Check that the custom name persists while the untouched default adapts.
4. Move up from Switch profile to Settings and then Photo Studio. Verify only one row is focused. Check mouse, keyboard and XInput independently.
5. Verify the current player, cancel a switch and make sure no restart occurs. Save, explicitly confirm a switch and verify the other player starts once. Test the last selection after closing and reopening VODKA.
6. Restore the original core path and confirm the first playthrough is still available.

Record the game build, launcher, plugin, input and display settings when reporting results. Automated tests cannot establish actual game timing.

## Package a release

From a clean Git checkout, build and test, then run `python3 scripts/package.py`. This creates a Windows ZIP with source, a separate source ZIP and `SHA256SUMS.txt` under `dist/`. Source archives are made from the exact committed tree, excluding local files and history. The script refuses tracked modifications. For future releases update the visible version, resource metadata, filenames, tests, release notes and tag together. Use a fresh tag for each published build. Do not replace an existing release silently.
