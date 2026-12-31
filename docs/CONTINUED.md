# Vodka Continued 1.1.5 · Windows x64 test build

**Players 1.1-rc.1 is experimental.** Automated checks cover launcher selection, profile paths and restart logic using simulated Windows and VISE APIs. Nobody has verified this build in gameplay yet. The confirmed Windows result for Players 1.0 applies only to original VODKA 0.7.5 and game 1.0.2.1.

## Test on Windows

1. Close the game and launcher. Back up the entire data directory, external bindings, launcher-config.json and any VISE files. Use a disposable portable copy with a separate data folder. Keep the two VODKA editions in separate folders.
2. Open Vodka Continued 1.1.5, select **Settings → Graphics → Renderer → Legacy**, and verify the core is the adjacent `vodka-continued.exe`. Launch the game once, then close it and the launcher. Native uses a separate helper and bypasses Players. Stay on Legacy for every session.
3. Run `VodkaPlayers-Setup-1.1-rc.1.exe`. Check the folder and configuration path. Setup needs a matching launcher configuration with the Legacy renderer. It leaves an existing pair of VISE loader and core files alone and stops if only one is present. A fresh installation uses the pinned VISE 0.6.0 bundle. Compatibility with other loaders or VISE versions is unknown.
4. Accept the offer to open Vodka Continued. Click **Play** and confirm the picker appears. If it does not, close the game before saving. Check that the selected core is `VodkaPlayers.exe` and the renderer is still Legacy. If the launcher reports a core mismatch, restore the original path before updating or repairing.
5. On test data, save with profile A. Choose **Esc → Switch profile**, confirm the restart and start a separate playthrough with B. Try the same manual slot number on both, allow an autosave, then switch back. Verify the two playthroughs and bindings are independent, the last profile is highlighted after restarting the launcher, and renaming preserves progress. The launcher may still share graphics overrides.
6. To roll back, restore the original core path to `vodka-continued.exe` in the launcher and close it. Follow [removal instructions](INSTALL.md#disable-or-remove) for Players files. Preserve shared VISE files and all save folders. Report the launcher, renderer, game and VISE versions, and the first step that failed. Do not upload personal paths, saves or game files.

## Проверка на Windows

**Players 1.1-rc.1 — тестовая сборка.** Автотесты имитируют работу Windows и VISE. Проверка в игре пока проведена только для Players 1.0 на оригинальной VODKA 0.7.5 со сборкой игры 1.0.2.1.

1. Закройте игру и лаунчер. Сделайте резервные копии всей папки данных, файла привязок, launcher-config.json и файлов VISE. Для теста используйте отдельную портативную установку с отдельной папкой данных. Не смешивайте два ядра в одной папке.
2. В Vodka Continued 1.1.5 выберите **Настройки → Графика → Рендерер → Legacy**. Проверьте путь к ядру `vodka-continued.exe` рядом с лаунчером. Запустите игру один раз, закройте её и лаунчер. Оставьте Legacy включённым. Native запускает игру в обход выбора профиля.
3. Запустите `VodkaPlayers-Setup-1.1-rc.1.exe`. Проверьте папку и путь к конфигурации. Установщик проверяет путь к ядру и режим Legacy. Если загрузчик и ядро VISE уже есть, установщик сохранит их. Если найден только один компонент, установка остановится. На чистой установке используется VISE 0.6.0. Совместимость с другими версиями не подтверждена.
4. Согласитесь запустить Vodka Continued и нажмите «Играть». Если выбор профиля не появился, закройте игру без сохранения. Проверьте путь к `VodkaPlayers.exe` и режим Legacy. При предупреждении о несовпадении версии ядра верните исходный путь перед обновлением или восстановлением лаунчера.
5. На тестовых данных сохранитесь в профиле A. Выберите **Esc → Сменить профиль** и подтвердите перезапуск с профилем B. Проверьте один и тот же номер слота, автосохранения и разные привязки клавиш. Переключитесь обратно, переименуйте игрока и перезапустите лаунчер. Убедитесь, что прогресс сохранился и выбран последний профиль. Лаунчер может применять общие настройки графики.
6. Для отката верните путь к `vodka-continued.exe` в лаунчере и закройте его. Уберите файлы Players по [инструкции](GUIDE.ru.md), сохранив общие файлы VISE и все папки сохранений. В отчёте укажите версии лаунчера, игры, VISE, режим рендерера и первый шаг со сбоем. Не публикуйте личные пути, сохранения и файлы игры.

## Implementation references

[Continued 1.1.5 source](https://git.gtahub.st/ClemEsBot1/vodka-continued/src/tag/vodka-continued-1.1.5/launcher/src-tauri/src) (c978c88). The Windows launcher passes the configured program the arguments `run <game> --execute` and supplies `LARP_DATA_DIR` and `LARP_MNK_BINDINGS`. See `platform/windows/launch.rs`, `platform/windows/paths.rs`, `config.rs`, `process/environment.rs` and `process/native.rs`. Both launchers use the same app identifier. The installer checks the selected folder against the saved program path before editing it. The profile catalog and session format are unchanged.
