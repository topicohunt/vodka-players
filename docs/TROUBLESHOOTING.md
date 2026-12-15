# Troubleshooting

**English** · [Русский](TROUBLESHOOTING.ru.md)

[Home](../README.md) · [Report a problem](https://github.com/topicohunt/vodka-players/issues/new/choose)

## The picker never appears

Start from **Play** in VODKA and check the core path. It should end in `VodkaPlayers.exe` with the original `vodka.exe` beside it. Launching the manager directly starts a preview that discards edits. Utility commands such as shader preparation pass through to the original core.

## My names changed after switching languages

Only untouched defaults follow VODKA's language. Save a custom name using the pencil in the actual launcher session. Check that both launches use the same data directory. See [Catalog recovery](DATA.md) if the list fails to load.

## Switch profile is missing from Esc

Check **Mods → VISE** for the loader and `VodkaPlayers.asi`. A normal installation includes both. An existing `vise.ini` can disable the overlay or change the plugin directory. Check `enable_overlay = true` in the `[vise]` section. Look for `VodkaPlayers: pause entry registered` in `vise.log`. Confirm that the game build matches VISE's compatibility profile. The startup picker remains available when the in-game plugin is unavailable.

## The title screen stays visible or the bottom row looks wrong

The title prompt and the two bottom menu rows use local image matching. Language, DPI, display modes and other overlays may affect detection. Continue manually on the account screen. For an icon flash, double selection or a skipped row, note the resolution, aspect ratio, input device and the exact sequence of actions. The original icon may be visible before the first successful match.

## The game did not restart

Select a different player, release the confirm button, choose **Yes**, then confirm again. Closing a running game discards unsaved progress. The foreground window must still belong to the game. Respond to any exit prompt within 30 seconds. A timeout does not start a second game or force the old one to exit. If needed, exit normally and select the other player in VODKA.

## Collect useful diagnostics

Use **Launch log** or inspect `%LOCALAPPDATA%\VodkaPlayers\launch.log`. A previous file can have the suffix `.prev`. Typical events include `profile session ready`, `menu: profile list opened`, `menu: confirmation requested` and `switch: requested normal exit`. Report the last relevant lines, versions, device and display mode. Redact personal paths. Keep saves, full configuration files, dumps, tokens and machine identifiers private.
