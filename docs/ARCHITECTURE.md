# Architecture

**English** · [Русский](ARCHITECTURE.ru.md)

[Build](BUILD.md) · [Data layout](DATA.md) · [Contributing](../CONTRIBUTING.md)

## Launch path

1. `setup.c` and `locate.h` locate the core. `configedit.h` validates JSON, checks ambiguous fields and updates only the configured runtime path. An installation journal supports failure rollback. The original core stays in place.
2. `players.c` is a Windows executable in front of the VODKA core. `logic.h` distinguishes game launches from utility calls by looking for `run` with `--execute` before the separator. Non-game commands pass through. Direct execution without arguments opens a temporary preview.
3. `picker.h` handles Windows input and drawing. `panel.h` and `theme.h` define the layout and palette. `language.h` resolves the launcher's top-level language. `catalog.h` and `persist.h` validate edits and the on-disk catalog. The picker reads save metadata only to display a last-saved hint.
4. The parent sets `LARP_DATA_DIR` and `LARP_MNK_BINDINGS` for the selected profile before launching the original executable. It records the most recently started ID for that data root. The profile IDs stay stable across renames and reordering.
5. `bridge.h` creates an inherited mapping for a single launch. The child receives a handle, never a global pending command file. `session.h` is the shared ABI. An independent plugin instance cannot switch users without a matching parent session.

## Pause menu and restart

`pause.c` registers the VISE pause entry, HUD and tick callbacks. `focus.h` and `pair.h` handle navigation between Settings and Switch profile. `icon_watch.c` and `row_mask.h` derive labels and positions from a narrow region of the running game. `switch_ui.h` draws the picker and confirmation over an opaque surface. `glyph.h` caches text drawn using Windows fonts. `title.c` handles the one-time continue prompt separately.

The pause page starts in the profile list. The current player is visible and excluded from possible destinations. Confirming another player opens a warning with **No** selected. Cancel returns to the list. An explicit **Yes** writes one request to the shared mapping.

The parent validates the ID, prepares its paths and checks the foreground window before requesting a normal close. It waits up to 30 seconds. Only a successful exit can lead to a replacement game. If the switch cannot proceed, the plugin receives a failure signal. No forced process termination or save operation is part of switching.

## Invariants for forks

- Check catalog integrity before localizing untouched defaults. Compare writes to the original bytes read from disk. A renamed profile stays under user control.
- Preserve the original player's save directory and never use a display name as a path. Reject unavailable targets instead of falling back to another player.
- Keep the confirmation default negative. Handle held input as one action and keep focus and selection separate.
- Keep the launcher and plugin session layouts in sync. Change the mapping version if the structure or semantics change.
- Never commit captured game frames, profiles or local paths. Unit tests can use synthetic inputs. Manual checks with private crops are optional.

The [build guide](BUILD.md) maps these behaviors to tests. The project has no account backend or network service.
